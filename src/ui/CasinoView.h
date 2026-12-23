#pragma once

#include "Scene.h"
#include "core/BlackjackGame.h"

#include <string>
#include <vector>

namespace space
{
    struct CardAnimation
    {
        bool _isDealer = false;
        int _handIndex = 0;
        int _cardIndex = 0;

        double _slideStart = 0.0;
        double _slideDuration = 0.22;

        bool _hasFlip = false;
        double _flipStart = 0.0;
        double _flipDuration = 0.20;

        bool _startsFaceDown = true;
        bool _endsFaceDown = false;
    };

    struct CardRenderState
    {
        bool _visible = true;
        bool _inFlight = false;
        double _slideProgress = 1.0;
        double _scaleX = 1.0;
        bool _showBack = false;
        bool _faceRevealed = true;
    };

    class CasinoAnimator
    {
    public:
        static constexpr double SlideDuration = 0.22;
        static constexpr double DealStagger = 0.12;
        static constexpr double DealerDrawStagger = 0.15;
        static constexpr double FlipDuration = 0.20;
        static constexpr double FlipLead = 0.06;

        void reset();
        void update(double elapsed);

        void onDeal(const BlackjackGame& game, int creditsAfterWager);
        void onHitOrDouble(const BlackjackGame& game, int handIndex, int newCardIndex, bool prevHoleHidden, int prevDealerCount, int creditsAfterWager);
        void onStand(const BlackjackGame& game, bool prevHoleHidden, int prevDealerCount, int creditsBeforeSettle);
        void onSplit(const BlackjackGame& game, bool prevHoleHidden, int prevDealerCount, int creditsAfterWager);

        bool isAnimating() const;
        int displayCredits(int actualCredits) const;
        const std::string& phaseLabel() const;
        CardRenderState evaluate(bool isDealer, int handIndex, int cardIndex, bool gameShowsFaceDown) const;

    private:
        std::vector<CardAnimation> _tracks;
        double _elapsed = 0.0;
        double _totalDuration = 0.0;
        int _displayCredits = 0;
        bool _hasDisplayCredits = false;
        std::string _phaseLabel;

        void appendDealerSequence(const BlackjackGame& game, int prevDealerCount, double& cursor);
        double trackEndTime(const CardAnimation& track) const;
    };

    class CasinoView final
    {
    public:
        static void compose(
            double width,
            double height,
            const World& world,
            const BlackjackGame& game,
            const CasinoAnimator& animator,
            const ViewState& state,
            std::vector<DrawCommand>& commands,
            std::vector<HitBox>& buttons);

    private:
        struct ScheduledCardDraw
        {
            Card _card;
            double _x = 0.0;
            double _y = 0.0;
            double _w = 0.0;
            double _h = 0.0;
            double _scaleX = 1.0;
            bool _showBack = false;
            bool _inFlight = false;
            std::uint32_t _borderColor = colors::Border;
        };

        static void rectangle(std::vector<DrawCommand>& commands, double x, double y, double width, double height, std::uint32_t color);
        static void outline(std::vector<DrawCommand>& commands, double x, double y, double width, double height, std::uint32_t color, double thickness = 1.0);
        static void circle(std::vector<DrawCommand>& commands, Vec2 center, double radius, std::uint32_t color, bool filled = true, double width = 1.0);
        static void line(std::vector<DrawCommand>& commands, Vec2 first, Vec2 second, std::uint32_t color, double width = 1.0);
        static void polygon(std::vector<DrawCommand>& commands, const std::vector<Vec2>& points, std::uint32_t color);
        static void text(std::vector<DrawCommand>& commands, double x, double y, const std::string& value, std::uint32_t color, int size);
        static void button(std::vector<DrawCommand>& commands, std::vector<HitBox>& buttons, double x, double y, double width, double height, const std::string& label, int action, Vec2 mouse, bool mouseDown, bool active = false, bool enabled = true);
        static void chipButton(std::vector<DrawCommand>& commands, std::vector<HitBox>& buttons, Vec2 center, double radius, const std::string& label, std::uint32_t chipColor, std::uint32_t stripeColor, int action, Vec2 mouse, bool mouseDown, bool enabled);

        static void drawSuitIcon(std::vector<DrawCommand>& commands, Vec2 center, double size, CardSuit suit, std::uint32_t color, double scaleX = 1.0);
        static void drawCardFaceScaled(std::vector<DrawCommand>& commands, double x, double y, double width, double height, double scaleX, const Card& card, std::uint32_t borderColor);
        static void drawCardBackScaled(std::vector<DrawCommand>& commands, double x, double y, double width, double height, double scaleX);
        static void drawCardSlot(std::vector<DrawCommand>& commands, double x, double y, double width, double height);
        static void drawDeckShoe(std::vector<DrawCommand>& commands, Vec2 deckTopLeft, double cardW, double cardH, int cardsRemaining);
        static void collectHandCards(
            const std::vector<Card>& cards,
            bool isDealer,
            int handIndex,
            bool hideSecondInGame,
            const CasinoAnimator& animator,
            Vec2 deckOrigin,
            double areaX,
            double areaWidth,
            double cardY,
            double cardW,
            double cardH,
            std::uint32_t borderColor,
            std::vector<ScheduledCardDraw>& settledDraws,
            std::vector<ScheduledCardDraw>& flyingDraws);
        static void flushCardDraws(std::vector<DrawCommand>& commands, const std::vector<ScheduledCardDraw>& draws);
        static std::string visibleHandTotalLabel(const BlackjackHand& hand, bool isDealer, int handIndex, bool hideSecondInGame, const CasinoAnimator& animator, bool showSoft);
        static void drawChipStackBadge(std::vector<DrawCommand>& commands, Vec2 center, double radius);
    };
}
