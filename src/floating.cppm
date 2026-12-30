// Mui, floating over a phone's terminal in place of a title bar: carried anywhere by a finger, left at the nearer side,
// and tapped to open what it holds beside it.
export module luban.os:floating;

import std;
import omui;

export namespace luban::os {

class Floating {
public:
    static constexpr float kSize = 52;  // the button's
    static constexpr float kGap = 10;   // … from the sides it is left at

    // `post` does a thing after the event that asked for it; `laid` says where the button is now, in the window.
    Floating(std::function<void(std::function<void()>)> post, std::function<omui::Rect()> laid);

    // The room it floats in, as laid out in the window, and how much of its bottom is left to others.
    void room(omui::Rect room, float below);
    // The button and what it holds: both are children of what fills the room.
    [[nodiscard]] std::vector<omui::Element> elements(omui::Element face, omui::Element holds);
    void close();

    [[nodiscard]] bool open() const;
    [[nodiscard]] float left() const;
    [[nodiscard]] float top() const;

private:
    void press(const omui::Value& at);
    void move(const omui::Value& at);
    void release();
    void tap();
    void place();  // where it was put, kept within the room there is now

    std::function<void(std::function<void()>)> post_;
    std::function<omui::Rect()>                laid_;
    omui::Signal<float>                        left_ = omui::signal<float>(480);  // it comes in from the right
    omui::Signal<float>                        top_ = omui::signal<float>(360);
    omui::Signal<bool>                         open_ = omui::signal<bool>(false);
    omui::Signal<omui::PopoverSide>            side_ = omui::signal<omui::PopoverSide>(omui::PopoverSide::below);
    omui::Rect                                 room_{};
    float                                      below_ = 0;
    bool                                       right_ = true;  // the side it is left at
    float                                      wanted_ = 0;    // the top it was put at: a smaller room for a while (a keyboard) does not move it for good
    omui::Point                                grab_{};  // where in the button it was taken
    omui::Point                                from_{};  // … and where in the window
    bool                                       held_ = false;
    bool                                       carried_ = false;  // moved far enough to be a carry, not a tap
    bool                                       placed_ = false;
};

}  // namespace luban::os
