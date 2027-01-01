module luban.os;

import std;
import omui;
import omui.ui.liquid_glass;

namespace luban::os {
namespace {

constexpr float kSlop = 8;  // a finger moves this much in a tap
constexpr float kRested = 0.55f;
constexpr float kSwollen = 1.16f;  // how large under a finger
constexpr float kCorner = 18;      // the card's corners, once the ground is out
constexpr double kFold = 0.4;      // seconds the ground takes back into the button

// How the ground goes: across at once and down after it, so the round is drawn out as a drop is — and ahead of what
// is on it.
const omui::Transition kAcross = omui::Transition::spring_with({520, 33, 1});
const omui::Transition kDown = omui::Transition::spring_with({330, 27, 1});
float number(const omui::Value& value, std::string_view key) {
    const auto* const one = value.get(key);
    return one ? static_cast<float>(one->as_double()) : 0.0f;
}

void absolute(omui::Element& element, omui::Prop<float> left, omui::Prop<float> top) {
    element.prop("position", omui::Source(omui::Value(std::string("absolute"))))
        .prop("left", std::move(left))
        .prop("top", std::move(top));
}

// Where what the button holds is: over everything and drawing nothing of its own — the ground under it is drawn out of
// the button — so that a press beside it, Escape and Back put it away. It says where it is laid out.
struct Held {
    static constexpr std::string_view name = "luban-held";
    static constexpr bool             overlay = true;
    omui::Services*                   services = nullptr;
    omui::NodeId                      node;
    omui::Rect                        box{0, 0, -1, -1};
    bool                              open = false;
    bool                              above = false;

    void mount(omui::Services& s, omui::NodeId n) { services = &s, node = n; }
    bool set_prop(std::string_view key, const omui::Value& value) {
        if (key != "open" && key != "above") return false;
        (key == "open" ? open : above) = value.as_bool();
        if (!open) box = {0, 0, -1, -1};  // said again when it opens again
        if (services) services->restyle(node);
        return true;
    }
    [[nodiscard]] omui::Placement placement() const {
        return {above ? omui::Placement::Side::above : omui::Placement::Side::below, omui::Placement::Anchor::previous, 8, false, false, true};
    }
    void style(const omui::Theme&, mlibs::layout::Style& s) const {
        s.display = open ? mlibs::layout::Display::flex : mlibs::layout::Display::none;
        s.direction = mlibs::layout::Direction::column;
    }
    void laid_out() {
        if (!open) return;
        const omui::Rect now = services->bounds(node);
        if (now.width <= 0 || (now.x == box.x && now.y == box.y && now.width == box.width && now.height == box.height)) return;
        box = now;
        services->emit(node, "laid", omui::Value{}.set("x", static_cast<double>(now.x)).set("y", static_cast<double>(now.y))
                                         .set("width", static_cast<double>(now.width)).set("height", static_cast<double>(now.height)));
    }
    void semantics(omui::SemanticsContext&, omui::spec::SemanticNode& said) const {
        if (open) said.actions.push_back({.name = "dismiss", .effect = omui::Effect::reversible});
    }
    omui::ActResult act(omui::ActContext&, std::string_view action) {
        if (action != "dismiss") return omui::ActResult::fail("it can only be put away");
        services->emit(node, "dismissed", omui::Value{});
        return omui::ActResult::done();
    }
};

}  // namespace

Floating::Floating(omui::Runtime& runtime, std::function<omui::Rect()> laid) : runtime_{&runtime}, laid_{std::move(laid)} {}

Floating::~Floating() {
    stop(holding_);
    stop(resting_);
    stop(folding_);
    stop(opening_);
}

void Floating::stop(std::uint64_t& timer) {
    if (timer) runtime_->cancel(std::exchange(timer, 0));
}

void Floating::room(omui::Rect room, float below) {
    if (!placed_) {
        wanted_ = room.height * 0.55f;
        rests();
    }
    room_ = room, below_ = below, placed_ = true;
    place();
}

// Folded, the ground is the button's own place, so that it is drawn out from there.
void Floating::waits() {
    if (open_.peek()) return;
    ground_left_.set(home_left_.peek()), ground_top_.set(home_top_.peek());
    ground_width_.set(kSize), ground_height_.set(kSize), ground_radius_.set(kSize / 2);
}

void Floating::place() {
    home_left_.set(right_ ? std::max(kGap, room_.width - kSize - kGap) : kGap);
    home_top_.set(std::clamp(wanted_, kGap, std::max(kGap, room_.height - below_ - kSize - kGap)));
    waits();
}

void Floating::stands_at(omui::Size room, omui::Point round) {
    alone_ = true, placed_ = true;
    room_ = {0, 0, room.width, room.height};
    wanted_ = round.y, right_ = round.x + kSize / 2 >= room.width / 2;
    home_left_.set(round.x), home_top_.set(round.y);
    waits();
    settings_.set(true);
    ground_shade_.set(1);
    // Opened a frame on, once the round has been drawn: what is drawn out is drawn out of something seen.
    opening_ = runtime_->after(omui::seconds(1.0 / 60), [this] {
        opening_ = 0;
        opens();
    });
}

void Floating::rests() {
    stop(resting_);
    shade_.set(1);
    if (alone_) return;
    resting_ = runtime_->after(omui::seconds(kRest), [this] {
        resting_ = 0;
        if (!down_ && !open_.peek()) shade_.set(kRested);
    });
}

void Floating::press(const omui::Value& at) {
    const auto box = laid_();
    grab_ = {number(at, "x"), number(at, "y")};
    from_ = {box.x + grab_.x, box.y + grab_.y};
    down_ = true, carried_ = false, meant_ = false, long_ = false;
    rests();
    scale_.set(kSwollen);  // it swells under a finger
    stop(holding_);
    // A finger that stays still means to hold: only then is the ring drawn — not as one is being carried.
    holding_ = runtime_->after(omui::seconds(kRingAfter), [this] {
        ring_.set(1);
        holding_ = runtime_->after(omui::seconds(kTapWithin - kRingAfter), [this] {
            meant_ = true;  // too long for a tap now
            holding_ = runtime_->after(omui::seconds(kRingAfter + kHold - kTapWithin), [this] {
                holding_ = 0;
                held();
            });
        });
    });
}

void Floating::held() {
    if (!down_ || carried_) return;
    long_ = true;
    if (open_.peek() && settings_.peek()) return ring_.set(0), scale_.set(1);  // (they are open)
    settings_.set(true);
    ring_.set(0);
    scale_.set(1);  // (her settings open; she is let be)
    opens();
}

void Floating::opens() {
    above_.set(home_top_.peek() + kSize / 2 > room_.height / 2);
    stop(folding_);
    ground_shade_.set(1);
    openings_.set(openings_.peek() + 1);
    open_.set(true);
}

// What is held is laid out there, in the window: the ground is drawn out to it.
void Floating::covers(omui::Rect card) {
    if (!open_.peek()) return;
    const omui::Rect at{card.x - room_.x, card.y - room_.y, card.width, card.height};
    ground_left_.set(at.x), ground_top_.set(at.y), ground_width_.set(at.width), ground_height_.set(at.height);
    ground_radius_.set(kCorner);
    unfolded_.set(true);
}

// Back into the button, the way it came.
void Floating::folds() {
    unfolded_.set(false);
    waits();
    stop(folding_);
    folding_ = runtime_->after(omui::seconds(kFold), [this] {
        folding_ = 0;
        ground_shade_.set(0);
    });
}

void Floating::move(const omui::Value& at) {
    if (!down_ || long_) return;
    const auto box = laid_();
    const omui::Point now{box.x + number(at, "x"), box.y + number(at, "y")};
    if (!carried_ && std::hypot(now.x - from_.x, now.y - from_.y) < kSlop) return;
    carried_ = true;
    stop(holding_);
    ring_.set(0);
    close();
    wanted_ = std::clamp(now.y - grab_.y - room_.y, kGap, std::max(kGap, room_.height - below_ - kSize - kGap));
    home_left_.set(std::clamp(now.x - grab_.x - room_.x, kGap, std::max(kGap, room_.width - kSize - kGap)));
    home_top_.set(wanted_);
    waits();
}

void Floating::release() {
    if (!std::exchange(down_, false)) return;
    stop(holding_);
    ring_.set(0);
    scale_.set(1);
    rests();
    if (!carried_) return;
    right_ = home_left_.peek() + kSize / 2 >= room_.width / 2;
    place();
    runtime_->queue().post([this] { carried_ = false; });  // (after the activation this release may bring)
}

void Floating::tap() {
    const bool held_on = std::exchange(meant_, false);  // (let go while the ring ran: nothing)
    if (carried_ || std::exchange(long_, false) || held_on) return;
    rests();
    if (open_.peek()) return close();
    settings_.set(false);
    opens();
}

void Floating::thrown(omui::Element& one, std::size_t n, std::size_t of) const {
    const auto to = [out = unfolded_](float in, float there) {
        return omui::Prop<float>(omui::computed([out, in, there] { return out.get() ? there : in; }));
    };
    one.prop("translate_x", to(right_ ? 14.0f : -14.0f, 0))
        .prop("translate_y", to(above_.peek() ? 10.0f : -10.0f, 0))
        .prop("scale", to(0.6f, 1))
        .prop("opacity", to(0, 1));
    // The nearest her first.
    const auto after = omui::seconds(0.06 + 0.022 * static_cast<double>(right_ ? of - 1 - n : n));
    auto spring = omui::Transition::spring_with({380, 26, 1});
    spring.delay = after;
    for (const auto* const property : {"translate_x", "translate_y", "scale"}) one.animate(property, spring);
    auto show = omui::Transition::tween(omui::seconds(0.12));
    show.delay = after;
    one.animate("opacity", show);
}

std::vector<omui::Element> Floating::elements(omui::Element face, std::function<omui::Element()> menu,
                                              std::function<omui::Element()> settings) {
    // The ground the card is drawn on: the round, drawn out.
    omui::BoxOptions under;
    under.id = "mui.ground";
    under.background = "surface";
    under.border_color = "border";
    under.border_width = 1.0f;
    under.shadow = "md";
    auto ground = omui::box(std::move(under));
    absolute(ground, omui::Prop<float>(ground_left_), omui::Prop<float>(ground_top_));
    ground.prop("width", omui::Prop<float>(ground_width_)).prop("height", omui::Prop<float>(ground_height_))
        .prop("radius", omui::Prop<float>(ground_radius_)).prop("opacity", omui::Prop<float>(ground_shade_))
        .prop("pointer_events", omui::Source(omui::Value(std::string("none"))));
    ground.animate("left", kAcross).animate("width", kAcross).animate("top", kDown).animate("height", kDown)
        .animate("radius", omui::Transition::tween(omui::seconds(0.3)));

    omui::ToolButtonOptions with;
    with.id = "mui";
    with.label = omui::translate("os.menu", omui::Value{});
    with.width = kSize;
    with.height = kSize;
    with.align_self = "start";
    with.on_activated = [this] { tap(); };
    with.on = {{"pointer_down", [this](const omui::Value& at) { press(at); }},
               {"pointer_move", [this](const omui::Value& at) { move(at); }},
               {"pointer_up", [this](const omui::Value&) { release(); }},
               {"pointer_cancel", [this](const omui::Value&) { release(); }}};
    with.animate = {{"opacity", omui::Transition::tween(omui::seconds(0.3))}};
    // Glass under her face: what is behind shows through it, frosted. (Where the program has no pixel effects, the
    // button's own translucent ground is what is seen.)
    omui::LiquidGlassOptions frosted;
    frosted.id = "mui.glass";
    frosted.radius = kSize / 2;
    frosted.blur = 5.0;
    auto glass = omui::liquid_glass(std::move(frosted));
    absolute(glass, omui::Source(omui::Value(0.0)), omui::Source(omui::Value(0.0)));
    glass.prop("width", omui::Source(omui::Value(static_cast<double>(kSize))))
        .prop("height", omui::Source(omui::Value(static_cast<double>(kSize))))
        .prop("pointer_events", omui::Source(omui::Value(std::string("none"))));
    // The round itself, inside the button: it is what is pressed smaller and lifted. The button keeps its shape, so that
    // where a finger is in it stays where it is in the window.
    omui::BoxOptions about;
    about.id = "mui.round";
    about.width = kSize;
    about.height = kSize;
    about.justify = "center";
    about.align = "center";
    auto round_of_her = omui::stack(std::move(about), {std::move(glass), std::move(face)});
    for (const auto& [name, value] : {std::pair<const char*, omui::Value>{"radius", omui::Value(static_cast<double>(kSize / 2))},
                                      {"background", omui::Value(std::string("glass"))}, {"border_width", omui::Value(1.0)},
                                      {"border_color", omui::Value(std::string("glass_edge"))}, {"shadow", omui::Value(std::string("lg"))}})
        round_of_her.prop(name, omui::Source(value));
    round_of_her.prop("scale", omui::Prop<float>(scale_));
    round_of_her.animate("scale", omui::Transition::spring_with());
    auto button = omui::tool_button(std::move(with), {std::move(round_of_her)});
    // The button is the round's size and shape: what a press draws over it is round too.
    for (const auto& [name, value] : {std::pair<const char*, omui::Value>{"padding", omui::Value(0.0)}, {"justify", omui::Value(std::string("center"))},
                                      {"align", omui::Value(std::string("center"))}, {"radius", omui::Value(static_cast<double>(kSize / 2))}})
        button.prop(name, omui::Source(value));
    button.prop("focusable", omui::Source(omui::Value(false))).prop("opacity", omui::Prop<float>(shade_));

    // The ring a hold draws: as much of a circle as the hold has lasted.
    omui::PathOptions round;
    round.id = "mui.ring";
    round.d = std::string("M30 2A28 28 0 1 1 29.99 2");
    round.stroke = std::string("accent");
    round.stroke_width = 3.0;
    round.view_box = std::string("0 0 60 60");
    round.width = kRing;
    round.height = kRing;
    round.animate = {{"trim", omui::Transition::tween(omui::seconds(kHold), hanim::ease::linear)}, {"left", omui::Transition::spring_with()},
                     {"top", omui::Transition::spring_with()}};
    auto ring = omui::path(std::move(round));
    constexpr float kOut = (kRing - kSize) / 2;
    absolute(ring, omui::Prop<float>(omui::computed([this] { return home_left_.get() - kOut; })),
             omui::Prop<float>(omui::computed([this] { return home_top_.get() - kOut; })));
    ring.prop("trim", omui::Prop<float>(ring_)).prop("pointer_events", omui::Source(omui::Value(std::string("none"))));
    // Gone as soon as the hold is over, not unwound.
    ring.prop("opacity", omui::Prop<float>(omui::computed([this] { return ring_.get() > 0 ? 1.0f : 0.0f; })));
    ring.animate("opacity", omui::Transition::tween(omui::seconds(0.08)));

    // The button's place, which what it holds is beside. The button is in it, so a press on her is not a press beside
    // the card.
    omui::BoxOptions there;
    there.id = "mui.home";
    there.width = kSize;
    there.height = kSize;
    there.animate = {{"left", omui::Transition::spring_with()}, {"top", omui::Transition::spring_with()}};
    auto home = omui::box(std::move(there), {std::move(button)});
    absolute(home, omui::Prop<float>(home_left_), omui::Prop<float>(home_top_));
    // Over other applications she is the round window above the card's: here only her place.
    if (alone_) home.prop("opacity", omui::Source(omui::Value(0.0)));

    // Each opening holds it anew, so that it comes out of her the same way every time.
    auto holds = omui::dynamic([this, menu = std::move(menu), settings = std::move(settings)]() -> std::vector<omui::Element> {
        auto one = omui::column({.id = "mui.holds"}, {settings_.get() ? settings() : menu()});
        one.key = std::format("mui.holds.{}", openings_.get());
        return {std::move(one)};
    });
    omui::Element held_by_it;
    held_by_it.id = "mui.panel";
    held_by_it.type = &omui::component_type<Held>();
    held_by_it.prop("open", omui::Prop<bool>(open_)).prop("above", omui::Prop<bool>(above_))
        .prop("role", omui::Source(omui::Value(std::string("dialog"))))
        .prop("label", omui::Source(omui::Value(omui::translate("os.menu", omui::Value{}))));
    // What is on the card comes up with the ground and goes before it: faded, moved a little, never scaled — its words
    // are drawn once, not again at every size (a phone's CPU draws each frame).
    const auto out_of_her = *omui::parse_json(R"({"use": "simple", "compose": ["fade"],
        "appear": {"presence": "rise_in", "distance": 8, "fade": 1.0}, "vanish": {"presence": "sink_out", "distance": 8, "fade": 0.5}})");
    held_by_it.prop("motion", omui::Source(omui::Value{}.set("enter", out_of_her).set("update", out_of_her).set("exit", out_of_her)));
    held_by_it.on("laid", [this](const omui::Value& said) {
        covers({number(said, "x"), number(said, "y"), number(said, "width"), number(said, "height")});
    });
    held_by_it.on("dismissed", [this](const omui::Value&) { close(); });
    held_by_it.child(std::move(holds));
    // (It is anchored to the sibling before it: the button's place.)
    return {std::move(ground), std::move(ring), std::move(home), std::move(held_by_it)};
}

void Floating::close() {
    if (opening_) return stop(opening_);  // (put away before it was out)
    if (!open_.peek()) return;
    open_.set(false);
    folds();
    rests();
}
bool Floating::open() const { return open_.peek() || opening_ != 0; }
bool Floating::shows_settings() const { return settings_.peek(); }
float Floating::left() const { return home_left_.peek(); }
float Floating::top() const { return home_top_.peek(); }

}  // namespace luban::os
