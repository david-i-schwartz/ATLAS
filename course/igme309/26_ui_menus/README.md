# 26 ui_menus — Day 24

## Before you start
Day 23: selection with a cursor and a modulo wrap. Day 2: members are state, and a screen *is* state. DSA1: `enum` and `switch`.

## What's new
- `enum class Screen` + one `switch` in `draw()` and one in `keyPressed()` is the entire screen system. Adding a screen is one enum value and two cases.
- The menu works three ways at once: Up/Down/Enter, hover, click. The click test uses the rectangles the menu drew (`getStringBoundingBox`).
- `ofTrueTypeFont` for real text, with a bitmap fallback; `ofxGui` for live settings; `ofSetEscapeQuitsApp(false)` so Esc means "back", not "crash out".
- This covers the final-project rubric's usability rows: intro, on-screen instructions, Start / Pause / Reset / Quit, credits.

## Try
1. Add a `GameOver` screen reached when the ball has bounced 20 times.
2. Make the menu data-driven: a `std::vector<std::pair<std::string, std::function<void()>>>` so `activate` disappears.
3. Save the gui settings with `gui.saveToFile("settings.xml")` on exit and load them in `setup`.
