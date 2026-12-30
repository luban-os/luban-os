// Mui, floating over a phone's terminal in place of a title bar: carried anywhere by a finger, left at the nearer side.
// A tap opens what it holds beside it; a press that is held draws a ring about it and opens its own settings.
export module luban.os:floating;

import std;
import omui;

export namespace luban::os {

class Floating {
public:
    static constexpr float  kSize = 52;      // the button's
    static constexpr float  kRing = 62;      // … and the ring's a hold draws about it
    static constexpr float  kGap = 10;       // … from the sides it is left at
    static constexpr double kHold = 0.45;    // seconds a press is held for before it is not a tap
    static constexpr double kRest = 4.0;     // … left alone for before it fades

    // `laid` says where the button is now, in the window.
    Floating(omui::Runtime& runtime, std::function<omui::Rect()> laid);
    ~Floating();
    Floating(const Floating&) = delete;
    Floating& operator=(const Floating&) = delete;

    // The room it floats in, as laid out in the window, and how much of its bottom is left to others.
    void room(omui::Rect room, float below);
    // The button (its glass, its face, the ring) and what it holds: `menu` by a tap, `settings` by a hold. All are
    // children of what fills the room.
    [[nodiscard]] std::vector<omui::Element> elements(omui::Element face, std::function<omui::Element()> menu,
                                                      std::function<omui::Element()> settings);
    void close();

    [[nodiscard]] bool open() const;
    [[nodiscard]] bool shows_settings() const;
    [[nodiscard]] float left() const;
    [[nodiscard]] float top() const;

private:
    void press(const omui::Value& at);
    void move(const omui::Value& at);
    void release();
    void tap();
    void held();   // the hold has lasted: its settings
    void rests();  // fades once it has been left alone
    void opens();
    void stop(std::uint64_t& timer);
    void place();  // where it was put, kept within the room there is now

    omui::Runtime*                    runtime_;
    std::function<omui::Rect()>       laid_;
    omui::Signal<float>               left_ = omui::signal<float>(480);  // it comes in from the right
    omui::Signal<float>               top_ = omui::signal<float>(360);
    omui::Signal<float>               ring_ = omui::signal<float>(0);    // how much of the ring is drawn
    omui::Signal<float>               scale_ = omui::signal<float>(1);
    omui::Signal<float>               shade_ = omui::signal<float>(1);   // its opacity
    omui::Signal<bool>                open_ = omui::signal<bool>(false);
    omui::Signal<bool>                settings_ = omui::signal<bool>(false);
    omui::Signal<omui::PopoverSide>   side_ = omui::signal<omui::PopoverSide>(omui::PopoverSide::below);
    omui::Rect                        room_{};
    float                             below_ = 0;
    bool                              right_ = true;  // the side it is left at
    float                             wanted_ = 0;    // the top it was put at: a smaller room for a while (a keyboard) does not move it for good
    omui::Point                       grab_{};  // where in the button it was taken
    omui::Point                       from_{};  // … and where in the window
    std::uint64_t                     holding_ = 0, resting_ = 0;  // timers
    bool                              down_ = false;
    bool                              carried_ = false;  // moved far enough to be a carry, not a tap
    bool                              long_ = false;     // held long enough to have opened the settings
    bool                              placed_ = false;
};

}  // namespace luban::os
