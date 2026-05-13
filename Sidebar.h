#pragma once
#include <SFML/Graphics.hpp>
#include <string>
#include "Constants.h"

// -------------------------------------------------------
// UIButton — a clickable rectangle with label
// -------------------------------------------------------
struct UIButton
{
    sf::RectangleShape rect;
    sf::Text           label;
    sf::Text           costLabel;
    bool               hovered;
    int                towerType;  // which tower this button spawns (-1 = none)

    UIButton() : hovered(false), towerType(-1) {}
};

// -------------------------------------------------------
// Sidebar — right panel with tower buttons, wave info, HUD
// -------------------------------------------------------
class Sidebar
{
public:
    Sidebar() : mSelectedTower(-1), mButtonCount(0) {}

    void init(sf::Font& font)
    {
        mFont = &font;

        // Tower button definitions
        struct BtnDef { const char* name; int cost; sf::Color col; int type; };
        BtnDef defs[5] = {
            { "Cannon\n$50",   COST_CANNON,     sf::Color(220,100,20),  0 },
            { "Sniper\n$75",   COST_SNIPER,     sf::Color(30,60,150),   1 },
            { "MachGun\n$60",  COST_MACHINEGUN, sf::Color(34,139,34),   2 },
            { "Slow\n$65",     COST_SLOW,       sf::Color(0,180,180),   3 },
            { "Poison\n$80",   COST_POISON,     sf::Color(128,0,128),   4 },
        };

        float btnX = static_cast<float>(SIDEBAR_X) + 10.f;
        float btnY = 160.f;
        float btnW = static_cast<float>(SIDEBAR_WIDTH) - 20.f;
        float btnH = 58.f;
        float gap  = 10.f;

        for (int i = 0; i < 5; ++i)
        {
            UIButton& b = mButtons[i];
            b.towerType = defs[i].type;
            b.hovered   = false;

            b.rect.setSize(sf::Vector2f(btnW, btnH));
            b.rect.setPosition(btnX, btnY + i * (btnH + gap));
            b.rect.setFillColor(defs[i].col);
            b.rect.setOutlineThickness(2.f);
            b.rect.setOutlineColor(sf::Color::White);

            b.label.setFont(*mFont);
            b.label.setString(defs[i].name);
            b.label.setCharacterSize(14);
            b.label.setFillColor(sf::Color::White);
            b.label.setPosition(btnX + 8.f, btnY + i * (btnH + gap) + 8.f);
        }
        mButtonCount = 5;

        // HUD texts
        mGoldText.setFont(*mFont);
        mGoldText.setCharacterSize(18);
        mGoldText.setFillColor(sf::Color(255, 215, 0));
        mGoldText.setPosition(static_cast<float>(SIDEBAR_X) + 10.f, 10.f);

        mLivesText.setFont(*mFont);
        mLivesText.setCharacterSize(18);
        mLivesText.setFillColor(sf::Color(255, 80, 80));
        mLivesText.setPosition(static_cast<float>(SIDEBAR_X) + 10.f, 40.f);

        mWaveText.setFont(*mFont);
        mWaveText.setCharacterSize(18);
        mWaveText.setFillColor(sf::Color(200, 200, 255));
        mWaveText.setPosition(static_cast<float>(SIDEBAR_X) + 10.f, 70.f);

        mHintText.setFont(*mFont);
        mHintText.setCharacterSize(12);
        mHintText.setFillColor(sf::Color(180, 180, 180));
        mHintText.setPosition(static_cast<float>(SIDEBAR_X) + 10.f, 100.f);
        mHintText.setString("SPACE = Start Wave\nClick grid = Place Tower\nESC = Deselect");

        mSelectionText.setFont(*mFont);
        mSelectionText.setCharacterSize(13);
        mSelectionText.setFillColor(sf::Color::Yellow);
        mSelectionText.setPosition(static_cast<float>(SIDEBAR_X) + 10.f, 570.f);
    }

    void update(sf::Vector2i mousePos, int gold, int lives, int wave, bool waveActive)
    {
        // Update HUD
        mGoldText.setString("Gold: " + std::to_string(gold));
        mLivesText.setString("Lives: " + std::to_string(lives));

        std::string wStr = "Wave: " + std::to_string(wave) + " / " + std::to_string(TOTAL_WAVES);
        if (waveActive) wStr += " [ACTIVE]";
        else if (wave < TOTAL_WAVES) wStr += " [SPACE]";
        else wStr += " [DONE]";
        mWaveText.setString(wStr);

        // Hover state
        for (int i = 0; i < mButtonCount; ++i)
        {
            mButtons[i].hovered = mButtons[i].rect.getGlobalBounds().contains(
                static_cast<float>(mousePos.x), static_cast<float>(mousePos.y));
        }

        // Selection label
        if (mSelectedTower >= 0)
        {
            const char* names[5] = {"Cannon","Sniper","MachineGun","Slow","Poison"};
            mSelectionText.setString("Selected: " + std::string(names[mSelectedTower]));
        }
        else
        {
            mSelectionText.setString("No tower selected");
        }
    }

    void render(sf::RenderWindow& window) const
    {
        // Sidebar background
        sf::RectangleShape bg(sf::Vector2f(static_cast<float>(SIDEBAR_WIDTH), static_cast<float>(WINDOW_HEIGHT)));
        bg.setPosition(static_cast<float>(SIDEBAR_X), 0.f);
        bg.setFillColor(sf::Color(30, 30, 40));
        window.draw(bg);

        // Divider line
        sf::RectangleShape divLine(sf::Vector2f(2.f, static_cast<float>(WINDOW_HEIGHT)));
        divLine.setPosition(static_cast<float>(SIDEBAR_X), 0.f);
        divLine.setFillColor(sf::Color(80, 80, 100));
        window.draw(divLine);

        window.draw(mGoldText);
        window.draw(mLivesText);
        window.draw(mWaveText);
        window.draw(mHintText);
        window.draw(mSelectionText);

        for (int i = 0; i < mButtonCount; ++i)
        {
            const UIButton& b = mButtons[i];
            sf::RectangleShape r = b.rect;

            // Highlight selected or hovered
            if (b.towerType == mSelectedTower)
                r.setOutlineColor(sf::Color::Yellow);
            else if (b.hovered)
                r.setOutlineColor(sf::Color(200, 200, 200));
            else
                r.setOutlineColor(sf::Color(60, 60, 60));

            window.draw(r);
            window.draw(b.label);
        }
    }

    // Returns tower type index (0-4) if a button was clicked, else -1
    int handleClick(sf::Vector2i mousePos)
    {
        for (int i = 0; i < mButtonCount; ++i)
        {
            if (mButtons[i].rect.getGlobalBounds().contains(
                    static_cast<float>(mousePos.x), static_cast<float>(mousePos.y)))
            {
                mSelectedTower = mButtons[i].towerType;
                return mSelectedTower;
            }
        }
        return -1;
    }

    int  getSelectedTower() const { return mSelectedTower; }
    void clearSelection()         { mSelectedTower = -1; }

private:
    sf::Font*  mFont;
    UIButton   mButtons[5];
    int        mButtonCount;
    int        mSelectedTower;

    sf::Text   mGoldText;
    sf::Text   mLivesText;
    sf::Text   mWaveText;
    sf::Text   mHintText;
    sf::Text   mSelectionText;
};
