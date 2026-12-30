module luban.os;

import std;
import omui;
import omui.ui.liquid_glass;

namespace luban::os {
namespace {

constexpr float kSlop = 8;  // a finger moves this much in a tap
constexpr float kRested = 0.55f;

float number(const omui::Value& value, std::string_view key) {
    const auto* const one = value.get(key);
    return one ? static_cast<float>(one->as_double()) : 0.0f;
}

void absolute(omui::Element& element, omui::Prop<float> left, omui::Prop<float> top) {
    element.prop("position", omui::Source(omui::Value(std::string("absolute"))))
        .prop("left", std::move(left))
        .prop("top", std::move(top));
}

}  // namespace

Floating::Floating(omui::Runtime& runtime, std::function<omui::Rect()> laid) : runtime_{&runtime}, laid_{std::move(laid)} {}

Floating::~Floating() {
    stop(holding_);
    stop(resting_);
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

void Floating::place() {
    left_.set(right_ ? std::max(kGap, room_.width - kSize - kGap) : kGap);
    top_.set(std::clamp(wanted_, kGap, std::max(kGap, room_.height - below_ - kSize - kGap)));
}

void Floating::rests() {
    stop(resting_);
    shade_.set(1);
    resting_ = runtime_->after(omui::seconds(kRest), [this] {
        resting_ = 0;
        if (!down_ && !open_.peek()) shade_.set(kRested);
    });
}

void Floating::press(const omui::Value& at) {
    const auto box = laid_();
    grab_ = {number(at, "x"), number(at, "y")};
    from_ = {box.x + grab_.x, box.y + grab_.y};
    down_ = true, carried_ = false, long_ = false;
    rests();
    scale_.set(0.92f);
    ring_.set(1);
    stop(holding_);
    holding_ = runtime_->after(omui::seconds(kHold), [this] {
        holding_ = 0;
        held();
    });
}

void Floating::held() {
    if (!down_ || carried_) return;
    long_ = true;
    settings_.set(true);
    ring_.set(0);
    scale_.set(1);
    opens();
}

void Floating::opens() {
    side_.set(top_.peek() + kSize / 2 > room_.height / 2 ? omui::PopoverSide::above : omui::PopoverSide::below);
    open_.set(true);
}

void Floating::move(const omui::Value& at) {
    if (!down_ || long_) return;
    const auto box = laid_();
    const omui::Point now{box.x + number(at, "x"), box.y + number(at, "y")};
    if (!carried_ && std::hypot(now.x - from_.x, now.y - from_.y) < kSlop) return;
    carried_ = true;
    stop(holding_);
    ring_.set(0);
    scale_.set(1.08f);  // lifted
    open_.set(false);
    left_.set(std::clamp(now.x - grab_.x - room_.x, kGap, std::max(kGap, room_.width - kSize - kGap)));
    wanted_ = std::clamp(now.y - grab_.y - room_.y, kGap, std::max(kGap, room_.height - below_ - kSize - kGap));
    top_.set(wanted_);
}

void Floating::release() {
    if (!std::exchange(down_, false)) return;
    stop(holding_);
    ring_.set(0);
    scale_.set(1);
    rests();
    if (!carried_) return;
    right_ = left_.peek() + kSize / 2 >= room_.width / 2;
    place();
    runtime_->queue().post([this] { carried_ = false; });  // (after the activation this release may bring)
}

void Floating::tap() {
    if (carried_ || std::exchange(long_, false)) return;
    rests();
    if (open_.peek()) return open_.set(false);
    settings_.set(false);
    opens();
}

std::vector<omui::Element> Floating::elements(omui::Element face, std::function<omui::Element()> menu,
                                              std::function<omui::Element()> settings) {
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
    with.animate = {{"left", omui::Transition::spring_with()}, {"top", omui::Transition::spring_with()},
                    {"opacity", omui::Transition::tween(omui::seconds(0.3))}};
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
    absolute(button, omui::Prop<float>(left_), omui::Prop<float>(top_));
    button.prop("focusable", omui::Source(omui::Value(false))).prop("opacity", omui::Prop<float>(shade_));

    // The ring a hold draws: as much of a circle as the hold has lasted.
    omui::PathOptions round;
    round.id = "mui.ring";
    round.d = std::string("M31 2A29 29 0 1 1 30.99 2");
    round.stroke = std::string("accent");
    round.stroke_width = 3.0;
    round.view_box = std::string("0 0 62 62");
    round.width = kRing;
    round.height = kRing;
    round.animate = {{"trim", omui::Transition::tween(omui::seconds(kHold))}, {"left", omui::Transition::spring_with()},
                     {"top", omui::Transition::spring_with()}};
    auto ring = omui::path(std::move(round));
    constexpr float kOut = (kRing - kSize) / 2;
    absolute(ring, omui::Prop<float>(omui::computed([this] { return left_.get() - kOut; })),
             omui::Prop<float>(omui::computed([this] { return top_.get() - kOut; })));
    ring.prop("trim", omui::Prop<float>(ring_)).prop("pointer_events", omui::Source(omui::Value(std::string("none"))));

    auto holds = omui::dynamic([this, menu = std::move(menu), settings = std::move(settings)]() -> std::vector<omui::Element> {
        return {settings_.get() ? settings() : menu()};
    });
    auto held_by_it = omui::popover({.id = "mui.panel", .arrow = false, .label = omui::translate("os.menu", omui::Value{}), .open = open_, .side = side_,
                                     .on_closed = [this] { open_.set(false), rests(); }},
                                    {std::move(holds)});
    // (The popover is anchored to the sibling before it: the button.)
    return {std::move(ring), std::move(button), std::move(held_by_it)};
}

void Floating::close() { open_.set(false); }
bool Floating::open() const { return open_.peek(); }
bool Floating::shows_settings() const { return settings_.peek(); }
float Floating::left() const { return left_.peek(); }
float Floating::top() const { return top_.peek(); }

}  // namespace luban::os
