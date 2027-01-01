// Mui, floating over a phone's terminal in place of a title bar: carried anywhere by a finger, left at the nearer side.
// A tap opens what it holds beside it; a press that stays still draws a ring about it which, run its course, opens its
// own settings.
export module luban.os:floating;

import std;
import omui;

export namespace luban::os {

class Floating {
public:
    static constexpr float  kSize = 46;      // the button's: her head is seven tenths of it
    static constexpr float  kRing = 60;      // … and the ring's a hold draws about it
    static constexpr float  kGap = 10;       // … from the sides it is left at
    static constexpr double kRingAfter = 0.2;  // seconds a press stays still before the ring begins
    static constexpr double kHold = 0.8;       // … and the seconds the ring then takes, after which it is held
    static constexpr double kTapWithin = 0.35;  // a press let go sooner than this is still a tap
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
    // Alone in a window over other applications, `room` large: her place at `round` in it, her settings open. She does
    // not rest there, and nothing presses her but her own window's host.
    void stands_at(omui::Size room, omui::Point round);
    // Whether the card is out: what is thrown from her follows it.
    [[nodiscard]] omui::Signal<bool> unfolded() const { return unfolded_; }
    // `one`, the n-th of the `of` in a card's row of colourings: in from the side she is on, one after another.
    void thrown(omui::Element& one, std::size_t n, std::size_t of) const;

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
    void waits();                        // folded, the ground is at her place
    void covers(omui::Rect card);        // what is held is laid out there, in the window: drawn out to it
    void folds();                        // … and back into the button

    omui::Runtime*                    runtime_;
    std::function<omui::Rect()>       laid_;
    omui::Signal<float>               ring_ = omui::signal<float>(0);    // how much of the ring is drawn
    omui::Signal<float>               scale_ = omui::signal<float>(1);
    omui::Signal<float>               shade_ = omui::signal<float>(1);   // its opacity
    omui::Signal<bool>                open_ = omui::signal<bool>(false);
    omui::Signal<bool>                settings_ = omui::signal<bool>(false);
    omui::Signal<bool>                above_ = omui::signal<bool>(false);  // where what it holds opens
    omui::Signal<bool>                unfolded_ = omui::signal<bool>(false);
    omui::Signal<std::int64_t>        openings_ = omui::signal<std::int64_t>(0);
    omui::Signal<float>               home_left_ = omui::signal<float>(480);  // the button's place
    omui::Signal<float>               home_top_ = omui::signal<float>(360);
    omui::Signal<float>               ground_left_ = omui::signal<float>(0), ground_top_ = omui::signal<float>(0);
    omui::Signal<float>               ground_width_ = omui::signal<float>(kSize), ground_height_ = omui::signal<float>(kSize);
    omui::Signal<float>               ground_radius_ = omui::signal<float>(kSize / 2);
    omui::Signal<float>               ground_shade_ = omui::signal<float>(0);  // unseen while nothing is held
    omui::Rect                        room_{};
    float                             below_ = 0;
    bool                              right_ = true;  // the side it is left at
    float                             wanted_ = 0;    // the top it was put at: a smaller room for a while (a keyboard) does not move it for good
    omui::Point                       grab_{};  // where in the button it was taken
    omui::Point                       from_{};  // … and where in the window
    std::uint64_t                     holding_ = 0, resting_ = 0, folding_ = 0, opening_ = 0;  // timers
    bool                              down_ = false;
    bool                              carried_ = false;  // moved far enough to be a carry, not a tap
    bool                              meant_ = false;    // still long enough to be meant as a hold: no tap any more
    bool                              long_ = false;     // held long enough to have opened the settings
    bool                              placed_ = false;
    bool                              alone_ = false;    // in a window of her own, over other applications
};

}  // namespace luban::os
