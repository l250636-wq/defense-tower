#pragma once
#include <SFML/Graphics.hpp>
#include <string>
#include <cmath>
#include "Constants.h"

// -------------------------------------------------------
// MenuState: which screen the menu is showing
// -------------------------------------------------------
enum class MenuState { MainMenu, PauseMenu, None };

// -------------------------------------------------------
// MenuResult: what the player chose
// -------------------------------------------------------
enum class MenuResult
{
    None,
    StartSShape,
    StartZigZag,
    StartSpiral,
    Resume,
    NewGame,
    Exit
};

// -------------------------------------------------------
// A single menu button
// -------------------------------------------------------
struct MenuButton
{
    sf::RectangleShape rect;
    sf::Text           label;
    bool               hovered;
    MenuResult         result;

    MenuButton() : hovered(false), result(MenuResult::None) {}
};

// -------------------------------------------------------
// Menu — handles both main menu and pause menu rendering
// + keyboard/mouse navigation
// -------------------------------------------------------
class Menu
{
public:
    static const int MAX_BUTTONS = 8;

    Menu() : mState(MenuState::None), mButtonCount(0),
             mSelectedIndex(0), mGlowTimer(0.f), mFont(nullptr) {}

    void init(sf::Font& font)
    {
        mFont = &font;

        // Title
        mTitle.setFont(*mFont);
        mTitle.setString("Defense Tower");
        mTitle.setCharacterSize(96);
        mTitle.setStyle(sf::Text::Bold);

        // Subtitle
        mSubtitle.setFont(*mFont);
        mSubtitle.setString("Developed by  Shabi & Co.");
        mSubtitle.setCharacterSize(28);
        mSubtitle.setFillColor(sf::Color(180, 180, 220));

        // Glow layers (drawn behind main title)
        for (int i = 0; i < GLOW_LAYERS; ++i)
        {
            mGlowTitle[i].setFont(*mFont);
            mGlowTitle[i].setString("Defense Tower");
            mGlowTitle[i].setCharacterSize(96);
            mGlowTitle[i].setStyle(sf::Text::Bold);
        }
    }

    void showMainMenu()  { mState = MenuState::MainMenu;  buildMainButtons();  mSelectedIndex = 0; }
    void showPauseMenu() { mState = MenuState::PauseMenu; buildPauseButtons(); mSelectedIndex = 0; }
    void hide()          { mState = MenuState::None; }

    MenuState  getState() const { return mState; }
    bool       isVisible() const { return mState != MenuState::None; }

    // Returns a result if an action was taken, else MenuResult::None
    MenuResult handleEvent(const sf::Event& ev)
    {
        if (mState == MenuState::None) return MenuResult::None;

        if (ev.type == sf::Event::KeyPressed)
        {
            if (ev.key.code == sf::Keyboard::Up)
            {
                if (mSelectedIndex > 0) --mSelectedIndex;
                else mSelectedIndex = mButtonCount - 1;
                return MenuResult::None;
            }
            if (ev.key.code == sf::Keyboard::Down)
            {
                mSelectedIndex = (mSelectedIndex + 1) % mButtonCount;
                return MenuResult::None;
            }
            if (ev.key.code == sf::Keyboard::Return || ev.key.code == sf::Keyboard::Space)
                return activate(mSelectedIndex);

            // ESC on main menu = exit; on pause menu = resume
            if (ev.key.code == sf::Keyboard::Escape)
            {
                if (mState == MenuState::MainMenu)  return MenuResult::Exit;
                if (mState == MenuState::PauseMenu) return MenuResult::Resume;
            }
        }

        if (ev.type == sf::Event::MouseMoved)
        {
            float mx = static_cast<float>(ev.mouseMove.x);
            float my = static_cast<float>(ev.mouseMove.y);
            for (int i = 0; i < mButtonCount; ++i)
            {
                if (mButtons[i].rect.getGlobalBounds().contains(mx, my))
                {
                    mSelectedIndex = i;
                    mButtons[i].hovered = true;
                }
                else
                    mButtons[i].hovered = false;
            }
        }

        if (ev.type == sf::Event::MouseButtonPressed &&
            ev.mouseButton.button == sf::Mouse::Left)
        {
            float mx = static_cast<float>(ev.mouseButton.x);
            float my = static_cast<float>(ev.mouseButton.y);
            for (int i = 0; i < mButtonCount; ++i)
                if (mButtons[i].rect.getGlobalBounds().contains(mx, my))
                    return activate(i);
        }

        return MenuResult::None;
    }

    void update(float dt)
    {
        mGlowTimer += dt;
    }

    void render(sf::RenderWindow& window)
    {
        if (mState == MenuState::None) return;

        // Dark semi-transparent full-screen backdrop
        sf::RectangleShape backdrop(sf::Vector2f(
            static_cast<float>(WINDOW_WIDTH),
            static_cast<float>(WINDOW_HEIGHT)));
        backdrop.setFillColor(sf::Color(8, 8, 20, 230));
        window.draw(backdrop);

        // Subtle grid lines for atmosphere
        drawGrid(window);

        // Glowing title
        drawGlowTitle(window);

        // Subtitle
        centerText(mSubtitle, WINDOW_WIDTH / 2.f,
                   static_cast<float>(WINDOW_HEIGHT) * 0.22f);
        window.draw(mSubtitle);

        // Buttons
        for (int i = 0; i < mButtonCount; ++i)
            drawButton(window, mButtons[i], i == mSelectedIndex);

        // Footer hint
        sf::Text hint;
        hint.setFont(*mFont);
        hint.setString("UP/DOWN to navigate    ENTER to select    ESC to " +
                       std::string(mState == MenuState::MainMenu ? "exit" : "resume"));
        hint.setCharacterSize(20);
        hint.setFillColor(sf::Color(100, 100, 140));
        centerText(hint, WINDOW_WIDTH / 2.f,
                   static_cast<float>(WINDOW_HEIGHT) - 44.f);
        window.draw(hint);
    }

private:
    static const int GLOW_LAYERS = 4;

    MenuState    mState;
    MenuButton   mButtons[MAX_BUTTONS];
    int          mButtonCount;
    int          mSelectedIndex;
    float        mGlowTimer;
    sf::Font*    mFont;

    sf::Text     mTitle;
    sf::Text     mSubtitle;
    sf::Text     mGlowTitle[GLOW_LAYERS];

    // -------------------------------------------------------
    // Button builders
    // -------------------------------------------------------
    void buildMainButtons()
    {
        mButtonCount = 0;

        struct BDef { const char* label; MenuResult res; };
        BDef defs[4] = {
            { "Map 1 : S-Shape Path",  MenuResult::StartSShape },
            { "Map 2 : Zig-Zag Path",  MenuResult::StartZigZag },
            { "Map 3 : Spiral Path",   MenuResult::StartSpiral  },
            { "Exit Game",             MenuResult::Exit         },
        };

        float totalH    = 4 * 70.f + 3 * 18.f;
        float startY    = WINDOW_HEIGHT * 0.42f;
        float centerX   = WINDOW_WIDTH  / 2.f;
        float btnW      = 480.f;
        float btnH      = 68.f;
        float gap       = 18.f;

        for (int i = 0; i < 4; ++i)
        {
            MenuButton& b = mButtons[mButtonCount++];
            b.result  = defs[i].res;
            b.hovered = false;

            b.rect.setSize(sf::Vector2f(btnW, btnH));
            b.rect.setOrigin(btnW / 2.f, btnH / 2.f);
            b.rect.setPosition(centerX, startY + i * (btnH + gap));
            b.rect.setOutlineThickness(2.f);

            b.label.setFont(*mFont);
            b.label.setString(defs[i].label);
            b.label.setCharacterSize(26);
        }
    }

    void buildPauseButtons()
    {
        mButtonCount = 0;

        struct BDef { const char* label; MenuResult res; };
        BDef defs[3] = {
            { "Resume",        MenuResult::Resume  },
            { "New Game",      MenuResult::NewGame },
            { "Exit Game",     MenuResult::Exit    },
        };

        float startY  = WINDOW_HEIGHT * 0.44f;
        float centerX = WINDOW_WIDTH  / 2.f;
        float btnW    = 400.f;
        float btnH    = 68.f;
        float gap     = 20.f;

        for (int i = 0; i < 3; ++i)
        {
            MenuButton& b = mButtons[mButtonCount++];
            b.result  = defs[i].res;
            b.hovered = false;

            b.rect.setSize(sf::Vector2f(btnW, btnH));
            b.rect.setOrigin(btnW / 2.f, btnH / 2.f);
            b.rect.setPosition(centerX, startY + i * (btnH + gap));
            b.rect.setOutlineThickness(2.f);

            b.label.setFont(*mFont);
            b.label.setString(defs[i].label);
            b.label.setCharacterSize(28);
        }
    }

    // -------------------------------------------------------
    // Activation
    // -------------------------------------------------------
    MenuResult activate(int idx)
    {
        if (idx < 0 || idx >= mButtonCount) return MenuResult::None;
        return mButtons[idx].result;
    }

    // -------------------------------------------------------
    // Drawing helpers
    // -------------------------------------------------------
    void centerText(sf::Text& t, float cx, float y) const
    {
        sf::FloatRect b = t.getLocalBounds();
        t.setOrigin(b.left + b.width / 2.f, b.top + b.height / 2.f);
        t.setPosition(cx, y);
    }

    void drawGlowTitle(sf::RenderWindow& window)
    {
        float cy     = static_cast<float>(WINDOW_HEIGHT) * 0.14f;
        float pulse  = 0.5f + 0.5f * std::sin(mGlowTimer * 2.5f);

        // Glow layers: large blurred offset copies in electric blue/cyan
        static const sf::Color glowCols[GLOW_LAYERS] = {
            sf::Color(0,   120, 255, 30),
            sf::Color(0,   180, 255, 50),
            sf::Color(100, 220, 255, 70),
            sf::Color(180, 240, 255, 90),
        };
        static const float offsets[GLOW_LAYERS] = { 12.f, 8.f, 5.f, 3.f };

        for (int i = 0; i < GLOW_LAYERS; ++i)
        {
            float alpha = static_cast<float>(glowCols[i].a) * (0.6f + 0.4f * pulse);
            sf::Color c = glowCols[i];
            c.a = static_cast<sf::Uint8>(alpha);

            for (int ox = -1; ox <= 1; ++ox)
            for (int oy = -1; oy <= 1; ++oy)
            {
                mGlowTitle[i].setFillColor(c);
                centerText(mGlowTitle[i],
                           WINDOW_WIDTH / 2.f + ox * offsets[i],
                           cy          + oy * offsets[i]);
                window.draw(mGlowTitle[i]);
            }
        }

        // Main sharp title — white with slight yellow tint, pulsing brightness
        sf::Uint8 bright = static_cast<sf::Uint8>(220.f + 35.f * pulse);
        mTitle.setFillColor(sf::Color(bright, bright, static_cast<sf::Uint8>(bright * 0.85f)));
        centerText(mTitle, WINDOW_WIDTH / 2.f, cy);
        window.draw(mTitle);
    }

    void drawButton(sf::RenderWindow& window, MenuButton& b, bool selected) const
    {
        // Colours
        if (selected)
        {
            float p = 0.5f + 0.5f * std::sin(mGlowTimer * 4.f);
            sf::Uint8 a = static_cast<sf::Uint8>(160.f + 60.f * p);
            b.rect.setFillColor(sf::Color(20, 40, 100, a));
            b.rect.setOutlineColor(sf::Color(80, 160, 255));
        }
        else
        {
            b.rect.setFillColor(sf::Color(15, 15, 35, 200));
            b.rect.setOutlineColor(sf::Color(50, 50, 90));
        }

        window.draw(b.rect);

        // Label centred inside button
        sf::FloatRect rb  = b.rect.getGlobalBounds();
        sf::FloatRect tb  = b.label.getLocalBounds();
        b.label.setOrigin(tb.left + tb.width / 2.f, tb.top + tb.height / 2.f);
        b.label.setPosition(rb.left + rb.width / 2.f, rb.top + rb.height / 2.f);
        b.label.setFillColor(selected ? sf::Color(100, 200, 255) : sf::Color(200, 200, 220));
        window.draw(b.label);
    }

    void drawGrid(sf::RenderWindow& window) const
    {
        sf::Color lineCol(30, 30, 60, 80);
        int step = 80;
        sf::RectangleShape h(sf::Vector2f(static_cast<float>(WINDOW_WIDTH), 1.f));
        sf::RectangleShape v(sf::Vector2f(1.f, static_cast<float>(WINDOW_HEIGHT)));
        h.setFillColor(lineCol);
        v.setFillColor(lineCol);
        for (int y = 0; y < WINDOW_HEIGHT; y += step)
        { h.setPosition(0.f, static_cast<float>(y)); window.draw(h); }
        for (int x = 0; x < WINDOW_WIDTH; x += step)
        { v.setPosition(static_cast<float>(x), 0.f); window.draw(v); }
    }
};
