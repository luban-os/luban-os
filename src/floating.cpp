module luban.os;

import std;
import omui;

namespace luban::os {
namespace {

constexpr float kSlop = 8;  // a finger moves this much in a tap

float number(const omui::Value& value, std::string_view key) {
    const auto* const one = value.get(key);
    return one ? static_cast<float>(one->as_double()) : 0.0f;
}

}  // namespace

Floating::Floating(std::function<void(std::function<void()>)> post, std::function<omui::Rect()> laid)
    : post_{std::move(post)}, laid_{std::move(laid)} {}

void Floating::room(omui::Rect room, float below) {
    if (!placed_) wanted_ = room.height * 0.55f;
    room_ = room, below_ = below, placed_ = true;
    place();
}

void Floating::place() {
    left_.set(right_ ? std::max(kGap, room_.width - kSize - kGap) : kGap);
    top_.set(std::clamp(wanted_, kGap, std::max(kGap, room_.height - below_ - kSize - kGap)));
}

void Floating::press(const omui::Value& at) {
    const auto box = laid_();
    grab_ = {number(at, "x"), number(at, "y")};
    from_ = {box.x + grab_.x, box.y + grab_.y};
    held_ = true, carried_ = false;
}

void Floating::move(const omui::Value& at) {
    if (!held_) return;
    const auto box = laid_();
    const omui::Point now{box.x + number(at, "x"), box.y + number(at, "y")};
    if (!carried_ && std::hypot(now.x - from_.x, now.y - from_.y) < kSlop) return;
    carried_ = true;
    open_.set(false);
    left_.set(std::clamp(now.x - grab_.x - room_.x, kGap, std::max(kGap, room_.width - kSize - kGap)));
    wanted_ = std::clamp(now.y - grab_.y - room_.y, kGap, std::max(kGap, room_.height - below_ - kSize - kGap));
    top_.set(wanted_);
}

void Floating::release() {
    if (!std::exchange(held_, false) || !carried_) return;
    right_ = left_.peek() + kSize / 2 >= room_.width / 2;
    place();
    post_([this] { carried_ = false; });  // (after the activation this release may bring)
}

void Floating::tap() {
    if (carried_) return;
    if (!open_.peek()) side_.set(top_.peek() + kSize / 2 > room_.height / 2 ? omui::PopoverSide::above : omui::PopoverSide::below);
    open_.set(!open_.peek());
}

std::vector<omui::Element> Floating::elements(omui::Element face, omui::Element holds) {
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
    with.animate = {{"left", omui::Transition::spring_with()}, {"top", omui::Transition::spring_with()}};
    auto button = omui::tool_button(std::move(with), {std::move(face)});
    // The button is the round itself: what a press draws over it is round too.
    for (const auto& [name, value] : {std::pair<const char*, omui::Value>{"padding", omui::Value(0.0)}, {"justify", omui::Value(std::string("center"))},
                                      {"align", omui::Value(std::string("center"))}, {"radius", omui::Value(static_cast<double>(kSize / 2))},
                                      {"background", omui::Value(std::string("surface"))}, {"border_width", omui::Value(1.0)},
                                      {"border_color", omui::Value(std::string("border"))}, {"shadow", omui::Value(std::string("md"))}})
        button.prop(name, omui::Source(value));
    button.prop("position", omui::Source(omui::Value(std::string("absolute"))))
        .prop("left", omui::Prop<float>(left_))
        .prop("top", omui::Prop<float>(top_))
        .prop("focusable", omui::Source(omui::Value(false)));
    auto held = omui::popover({.id = "mui.panel", .arrow = false, .label = omui::translate("os.menu", omui::Value{}), .open = open_, .side = side_,
                               .on_closed = [this] { open_.set(false); }},
                              {std::move(holds)});
    return {std::move(button), std::move(held)};
}

void Floating::close() { open_.set(false); }
bool Floating::open() const { return open_.peek(); }
float Floating::left() const { return left_.peek(); }
float Floating::top() const { return top_.peek(); }

}  // namespace luban::os
