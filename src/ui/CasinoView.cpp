#include "CasinoView.h"

#include <algorithm>
#include <cmath>
#include <string>

namespace space
{
    // =========================================================================
    // CasinoAnimator
    // =========================================================================

    void CasinoAnimator::reset()
    {
        _tracks.clear();
        _elapsed = 0.0;
        _totalDuration = 0.0;
        _displayCredits = 0;
        _hasDisplayCredits = false;
        _phaseLabel.clear();
    }

    double CasinoAnimator::trackEndTime(const CardAnimation& track) const
    {
        double end = track._slideStart + track._slideDuration;
        if (track._hasFlip)
        {
            end = std::max(end, track._flipStart + track._flipDuration);
        }
        return end;
    }

    void CasinoAnimator::update(double elapsed)
    {
        if (!isAnimating() || !std::isfinite(elapsed) || elapsed <= 0.0)
        {
            return;
        }

        _elapsed += std::min(elapsed, 0.05);
        if (_elapsed >= _totalDuration)
        {
            reset();
        }
    }

    bool CasinoAnimator::isAnimating() const
    {
        return _totalDuration > 0.0 && _elapsed < _totalDuration;
    }

    int CasinoAnimator::displayCredits(int actualCredits) const
    {
        return (isAnimating() && _hasDisplayCredits) ? _displayCredits : actualCredits;
    }

    const std::string& CasinoAnimator::phaseLabel() const
    {
        return _phaseLabel;
    }

    void CasinoAnimator::appendDealerSequence(const BlackjackGame& game, int prevDealerCount, double& cursor)
    {
        // Reveal dealer's hole card (index 1) via horizontal flip
        CardAnimation holeFlip;
        holeFlip._isDealer = true;
        holeFlip._handIndex = 0;
        holeFlip._cardIndex = 1;
        holeFlip._slideStart = 0.0;
        holeFlip._slideDuration = 0.0;
        holeFlip._hasFlip = true;
        holeFlip._flipStart = cursor;
        holeFlip._flipDuration = FlipDuration;
        holeFlip._startsFaceDown = true;
        holeFlip._endsFaceDown = false;
        _tracks.push_back(holeFlip);

        double maxEnd = trackEndTime(holeFlip);
        cursor += FlipDuration + 0.04;

        const int dealerCount = static_cast<int>(game.dealerHand()._cards.size());
        for (int i = std::max(2, prevDealerCount); i < dealerCount; ++i)
        {
            CardAnimation draw;
            draw._isDealer = true;
            draw._handIndex = 0;
            draw._cardIndex = i;
            draw._slideStart = cursor;
            draw._slideDuration = SlideDuration;
            draw._hasFlip = true;
            draw._flipStart = cursor + SlideDuration - FlipLead;
            draw._flipDuration = FlipDuration;
            draw._startsFaceDown = true;
            draw._endsFaceDown = false;
            _tracks.push_back(draw);

            maxEnd = std::max(maxEnd, trackEndTime(draw));
            cursor += DealerDrawStagger;
        }

        cursor = maxEnd;
    }

    void CasinoAnimator::onDeal(const BlackjackGame& game, int creditsAfterWager)
    {
        reset();
        if (game.playerHands().empty() || game.dealerHand()._cards.size() < 2)
        {
            return;
        }

        _displayCredits = creditsAfterWager;
        _hasDisplayCredits = true;
        _phaseLabel = "DEALING CARDS...";

        auto addDealt = [&](bool isDealer, int cardIdx, double start, bool stayFaceDown)
        {
            CardAnimation anim;
            anim._isDealer = isDealer;
            anim._handIndex = 0;
            anim._cardIndex = cardIdx;
            anim._slideStart = start;
            anim._slideDuration = SlideDuration;
            anim._startsFaceDown = true;
            if (stayFaceDown)
            {
                anim._hasFlip = false;
                anim._endsFaceDown = true;
            }
            else
            {
                anim._hasFlip = true;
                anim._flipStart = start + SlideDuration - FlipLead;
                anim._flipDuration = FlipDuration;
                anim._endsFaceDown = false;
            }
            _tracks.push_back(anim);
            _totalDuration = std::max(_totalDuration, trackEndTime(anim));
        };

        // Standard dealing order: Player 1 -> Dealer 1 -> Player 2 -> Dealer 2 (hole)
        addDealt(false, 0, 0.0 * DealStagger, false);
        addDealt(true,  0, 1.0 * DealStagger, false);
        addDealt(false, 1, 2.0 * DealStagger, false);

        if (game.dealerHoleHidden())
        {
            addDealt(true, 1, 3.0 * DealStagger, true);
        }
        else
        {
            // Natural Blackjack resolved immediately: land face-down then flip dealer hole card
            CardAnimation hole;
            hole._isDealer = true;
            hole._handIndex = 0;
            hole._cardIndex = 1;
            hole._slideStart = 3.0 * DealStagger;
            hole._slideDuration = SlideDuration;
            hole._hasFlip = true;
            hole._flipStart = _totalDuration + 0.04;
            hole._flipDuration = FlipDuration;
            hole._startsFaceDown = true;
            hole._endsFaceDown = false;
            _tracks.push_back(hole);
            _totalDuration = std::max(_totalDuration, trackEndTime(hole));
        }
    }

    void CasinoAnimator::onHitOrDouble(const BlackjackGame& game, int handIndex, int newCardIndex, bool prevHoleHidden, int prevDealerCount, int creditsAfterWager)
    {
        reset();
        _displayCredits = creditsAfterWager;
        _hasDisplayCredits = true;
        _phaseLabel = "DEALING CARD...";

        CardAnimation anim;
        anim._isDealer = false;
        anim._handIndex = handIndex;
        anim._cardIndex = newCardIndex;
        anim._slideStart = 0.0;
        anim._slideDuration = SlideDuration;
        anim._hasFlip = true;
        anim._flipStart = SlideDuration - FlipLead;
        anim._flipDuration = FlipDuration;
        anim._startsFaceDown = true;
        anim._endsFaceDown = false;
        _tracks.push_back(anim);

        double cursor = trackEndTime(anim);
        if (prevHoleHidden && !game.dealerHoleHidden())
        {
            cursor += 0.04;
            appendDealerSequence(game, prevDealerCount, cursor);
        }

        _totalDuration = cursor;
    }

    void CasinoAnimator::onStand(const BlackjackGame& game, bool prevHoleHidden, int prevDealerCount, int creditsBeforeSettle)
    {
        reset();
        if (!prevHoleHidden || game.dealerHoleHidden())
        {
            return;
        }

        _displayCredits = creditsBeforeSettle;
        _hasDisplayCredits = true;
        _phaseLabel = "DEALER TURN...";

        double cursor = 0.0;
        appendDealerSequence(game, prevDealerCount, cursor);
        _totalDuration = cursor;
    }

    void CasinoAnimator::onSplit(const BlackjackGame& game, bool prevHoleHidden, int prevDealerCount, int creditsAfterWager)
    {
        reset();
        _displayCredits = creditsAfterWager;
        _hasDisplayCredits = true;
        _phaseLabel = "SPLITTING HANDS...";

        double cursor = 0.0;
        for (int h = 0; h < static_cast<int>(game.playerHands().size()); ++h)
        {
            if (game.playerHands()[static_cast<std::size_t>(h)]._cards.size() >= 2)
            {
                CardAnimation anim;
                anim._isDealer = false;
                anim._handIndex = h;
                anim._cardIndex = 1;
                anim._slideStart = static_cast<double>(h) * DealStagger;
                anim._slideDuration = SlideDuration;
                anim._hasFlip = true;
                anim._flipStart = anim._slideStart + SlideDuration - FlipLead;
                anim._flipDuration = FlipDuration;
                anim._startsFaceDown = true;
                anim._endsFaceDown = false;
                _tracks.push_back(anim);
                cursor = std::max(cursor, trackEndTime(anim));
            }
        }

        if (prevHoleHidden && !game.dealerHoleHidden())
        {
            cursor += 0.04;
            appendDealerSequence(game, prevDealerCount, cursor);
        }

        _totalDuration = cursor;
    }

    CardRenderState CasinoAnimator::evaluate(bool isDealer, int handIndex, int cardIndex, bool gameShowsFaceDown) const
    {
        CardRenderState state;
        state._visible = true;
        state._inFlight = false;
        state._slideProgress = 1.0;
        state._scaleX = 1.0;
        state._showBack = gameShowsFaceDown;
        state._faceRevealed = !gameShowsFaceDown;

        if (!isAnimating())
        {
            return state;
        }

        for (const auto& track : _tracks)
        {
            if (track._isDealer != isDealer || track._handIndex != handIndex || track._cardIndex != cardIndex)
            {
                continue;
            }

            if (track._slideDuration > 0.0 && _elapsed < track._slideStart)
            {
                state._visible = false;
                state._inFlight = false;
                state._faceRevealed = false;
                return state;
            }

            if (track._slideDuration > 0.0 && _elapsed < track._slideStart + track._slideDuration)
            {
                double u = (_elapsed - track._slideStart) / track._slideDuration;
                double inv = 1.0 - std::clamp(u, 0.0, 1.0);
                state._slideProgress = 1.0 - inv * inv * inv; // Cubic ease-out
                state._inFlight = true;
            }
            else
            {
                state._slideProgress = 1.0;
                state._inFlight = false;
            }

            if (!track._hasFlip)
            {
                state._scaleX = 1.0;
                state._showBack = track._endsFaceDown;
                state._faceRevealed = !track._endsFaceDown;
            }
            else if (_elapsed < track._flipStart)
            {
                state._scaleX = 1.0;
                state._showBack = track._startsFaceDown;
                state._faceRevealed = !track._startsFaceDown;
            }
            else if (_elapsed < track._flipStart + track._flipDuration)
            {
                double f = std::clamp((_elapsed - track._flipStart) / track._flipDuration, 0.0, 1.0);
                if (f < 0.5)
                {
                    state._showBack = track._startsFaceDown;
                    state._scaleX = std::cos(f * Pi);
                }
                else
                {
                    state._showBack = track._endsFaceDown;
                    state._scaleX = -std::cos(f * Pi);
                }
                state._faceRevealed = !state._showBack;
                state._inFlight = true;
            }
            else
            {
                state._scaleX = 1.0;
                state._showBack = track._endsFaceDown;
                state._faceRevealed = !track._endsFaceDown;
            }

            return state;
        }

        return state;
    }

    // =========================================================================
    // CasinoView Primitive Helpers
    // =========================================================================

    void CasinoView::rectangle(std::vector<DrawCommand>& commands, double x, double y, double width, double height, std::uint32_t color)
    {
        DrawCommand command;
        command._kind = Primitive::Rectangle;
        command._position = { x, y };
        command._extent = { width, height };
        command._color = color;
        commands.push_back(std::move(command));
    }

    void CasinoView::outline(std::vector<DrawCommand>& commands, double x, double y, double width, double height, std::uint32_t color, double thickness)
    {
        rectangle(commands, x, y, width, thickness, color);
        rectangle(commands, x, y + height - thickness, width, thickness, color);
        rectangle(commands, x, y, thickness, height, color);
        rectangle(commands, x + width - thickness, y, thickness, height, color);
    }

    void CasinoView::circle(std::vector<DrawCommand>& commands, Vec2 center, double radius, std::uint32_t color, bool filled, double width)
    {
        DrawCommand command;
        command._kind = Primitive::Circle;
        command._position = center;
        command._radius = radius;
        command._color = color;
        command._filled = filled;
        command._width = width;
        commands.push_back(std::move(command));
    }

    void CasinoView::line(std::vector<DrawCommand>& commands, Vec2 first, Vec2 second, std::uint32_t color, double width)
    {
        DrawCommand command;
        command._kind = Primitive::Line;
        command._position = first;
        command._extent = second;
        command._color = color;
        command._width = width;
        commands.push_back(std::move(command));
    }

    void CasinoView::polygon(std::vector<DrawCommand>& commands, const std::vector<Vec2>& points, std::uint32_t color)
    {
        DrawCommand command;
        command._kind = Primitive::Polygon;
        command._points = points;
        command._color = color;
        commands.push_back(std::move(command));
    }

    void CasinoView::text(std::vector<DrawCommand>& commands, double x, double y, const std::string& value, std::uint32_t color, int size)
    {
        DrawCommand command;
        command._kind = Primitive::Text;
        command._position = { x, y };
        command._text = value;
        command._color = color;
        command._fontSize = size;
        commands.push_back(std::move(command));
    }

    void CasinoView::button(std::vector<DrawCommand>& commands, std::vector<HitBox>& buttons, double x, double y, double width, double height, const std::string& label, int action, Vec2 mouse, bool mouseDown, bool active, bool enabled)
    {
        HitBox box{ { x, y }, { width, height }, action, false };
        bool hovered = enabled && box.contains(mouse);
        bool pressed = hovered && mouseDown;

        double drawY = pressed ? y + 1.0 : y;

        std::uint32_t background = colors::Button;
        std::uint32_t foreground = colors::Text;
        std::uint32_t border = colors::Border;

        if (!enabled)
        {
            background = colors::DarkButton;
            foreground = colors::DarkText;
            border = colors::DarkPanel;
        }
        else if (pressed)
        {
            background = colors::Active;
            foreground = colors::White;
            border = colors::Gold;
        }
        else if (active)
        {
            background = colors::Active;
            foreground = colors::Green;
            border = colors::Green;
        }
        else if (hovered)
        {
            background = colors::Hover;
            border = colors::Gold;
        }

        rectangle(commands, x, drawY, width, height, background);
        outline(commands, x, drawY, width, height, border, 1.0);

        double approxTextWidth = static_cast<double>(label.size()) * 7.2;
        double textX = x + std::max(8.0, (width - approxTextWidth) * 0.5);
        double textY = drawY + (height - 15.0) * 0.5;
        text(commands, textX, textY, label, foreground, 12);

        if (enabled)
        {
            buttons.push_back(box);
        }
    }

    void CasinoView::chipButton(
        std::vector<DrawCommand>& commands,
        std::vector<HitBox>& buttons,
        Vec2 center,
        double radius,
        const std::string& label,
        std::uint32_t chipColor,
        std::uint32_t stripeColor,
        int action,
        Vec2 mouse,
        bool mouseDown,
        bool enabled)
    {
        HitBox box{
            { center._x - radius, center._y - radius },
            { radius * 2.0, radius * 2.0 },
            action,
            true
        };

        const bool hovered = enabled && box.contains(mouse);
        const bool pressed = hovered && mouseDown;

        Vec2 drawCenter = center;
        if (pressed)
        {
            drawCenter._y += 1.5;
        }
        else if (hovered)
        {
            drawCenter._y -= 2.0;
        }

        // Drop shadow under chip
        circle(commands, { center._x + 1.5, center._y + 3.0 }, radius, colors::Black);

        // Hover / pressed glow ring
        if (hovered)
        {
            circle(commands, drawCenter, radius + (pressed ? 1.5 : 3.0), colors::Gold, false, 2.0);
        }

        std::uint32_t bodyColor = enabled ? chipColor : colors::DarkButton;
        std::uint32_t edgeStripe = enabled ? stripeColor : colors::DarkText;
        std::uint32_t innerFace = enabled ? colors::CardFace : colors::DarkPanel;
        std::uint32_t labelColor = enabled ? colors::CardBlack : colors::DarkText;
        std::uint32_t rimColor = hovered ? colors::Gold : (enabled ? colors::Border : colors::DarkPanel);

        // Main circular chip body
        circle(commands, drawCenter, radius, bodyColor);

        // Outer dashed/striped edge ring (8 evenly spaced clay-chip stripes)
        constexpr int StripeCount = 8;
        for (int i = 0; i < StripeCount; ++i)
        {
            double angle = static_cast<double>(i) * (2.0 * Pi / static_cast<double>(StripeCount));
            Vec2 dir = direction(angle);
            Vec2 innerPt = drawCenter + dir * (radius - 5.2);
            Vec2 outerPt = drawCenter + dir * (radius - 0.8);
            line(commands, innerPt, outerPt, edgeStripe, 4.2);
        }

        // Outer rim outline
        circle(commands, drawCenter, radius, rimColor, false, 1.5);

        // Inner circular medallion and trim ring
        circle(commands, drawCenter, radius - 6.2, innerFace);
        circle(commands, drawCenter, radius - 7.8, enabled ? chipColor : colors::Border, false, 1.2);

        // Centered denomination label
        int fontSize = label.size() >= 5 ? 9 : 11;
        double charWidth = fontSize == 9 ? 5.6 : 6.6;
        double textX = drawCenter._x - static_cast<double>(label.size()) * charWidth * 0.5;
        double textY = drawCenter._y - (fontSize == 9 ? 6.0 : 7.0);
        text(commands, textX, textY, label, labelColor, fontSize);

        if (enabled)
        {
            buttons.push_back(box);
        }
    }

    // =========================================================================
    // Playing Card & Deck Drawing (with 2D Horizontal Flip Scaling)
    // =========================================================================

    void CasinoView::drawSuitIcon(std::vector<DrawCommand>& commands, Vec2 center, double size, CardSuit suit, std::uint32_t color, double scaleX)
    {
        const double cx = center._x;
        const double cy = center._y;
        const double s = size;
        const double sx = std::clamp(scaleX, 0.05, 1.0);

        auto pt = [&](double dx, double dy) -> Vec2
        {
            return { cx + dx * sx, cy + dy };
        };

        switch (suit)
        {
        case CardSuit::Diamonds:
            polygon(commands, {
                pt(0.0, -s * 1.15),
                pt(s * 0.85, 0.0),
                pt(0.0, s * 1.15),
                pt(-s * 0.85, 0.0)
            }, color);
            break;

        case CardSuit::Hearts:
            if (sx > 0.65)
            {
                circle(commands, pt(-s * 0.42, -s * 0.25), s * 0.48 * sx, color);
                circle(commands, pt(s * 0.42, -s * 0.25), s * 0.48 * sx, color);
            }
            else
            {
                polygon(commands, {
                    pt(-s * 0.85, -s * 0.15),
                    pt(-s * 0.42, -s * 0.72),
                    pt(0.0, -s * 0.25),
                    pt(s * 0.42, -s * 0.72),
                    pt(s * 0.85, -s * 0.15),
                    pt(0.0, s * 1.05)
                }, color);
                break;
            }
            polygon(commands, {
                pt(-s * 0.87, -s * 0.08),
                pt(s * 0.87, -s * 0.08),
                pt(0.0, s * 1.05)
            }, color);
            break;

        case CardSuit::Spades:
            polygon(commands, {
                pt(0.0, -s * 1.08),
                pt(s * 0.88, s * 0.12),
                pt(-s * 0.88, s * 0.12)
            }, color);
            if (sx > 0.65)
            {
                circle(commands, pt(-s * 0.42, s * 0.22), s * 0.45 * sx, color);
                circle(commands, pt(s * 0.42, s * 0.22), s * 0.45 * sx, color);
            }
            polygon(commands, {
                pt(0.0, s * 0.25),
                pt(s * 0.42, s * 1.05),
                pt(-s * 0.42, s * 1.05)
            }, color);
            break;

        case CardSuit::Clubs:
            if (sx > 0.65)
            {
                circle(commands, pt(0.0, -s * 0.42), s * 0.44 * sx, color);
                circle(commands, pt(-s * 0.45, s * 0.18), s * 0.44 * sx, color);
                circle(commands, pt(s * 0.45, s * 0.18), s * 0.44 * sx, color);
                circle(commands, pt(0.0, s * 0.05), s * 0.25 * sx, color);
            }
            else
            {
                polygon(commands, {
                    pt(0.0, -s * 0.85),
                    pt(s * 0.85, s * 0.2),
                    pt(-s * 0.85, s * 0.2)
                }, color);
            }
            polygon(commands, {
                pt(0.0, s * 0.15),
                pt(s * 0.42, s * 1.05),
                pt(-s * 0.42, s * 1.05)
            }, color);
            break;
        }
    }

    void CasinoView::drawCardFaceScaled(std::vector<DrawCommand>& commands, double x, double y, double width, double height, double scaleX, const Card& card, std::uint32_t borderColor)
    {
        const double sx = std::clamp(scaleX, 0.0, 1.0);
        const double visW = std::max(2.0, width * sx);
        const double visX = x + (width - visW) * 0.5;

        // Drop shadow scaled with card width
        rectangle(commands, visX + 3.5 * sx + 0.5, y + 5.0, visW, height, colors::CardShadow);

        // Edge-on flip midpoint
        if (visW < 8.0)
        {
            rectangle(commands, visX, y, visW, height, colors::CardFace);
            return;
        }

        // Card outer frame and ivory face
        rectangle(commands, visX, y, visW, height, borderColor);
        rectangle(commands, visX + 2.0, y + 2.0, visW - 4.0, height - 4.0, colors::CardFace);

        std::uint32_t ink = card.isRed() ? colors::CardRed : colors::CardBlack;
        std::string rank = card.rankLabel();

        // Subtle inner frame for face cards & Ace
        if (sx > 0.45 && (card._rank == CardRank::Ace || card._rank == CardRank::Jack || card._rank == CardRank::Queen || card._rank == CardRank::King))
        {
            double padX = 14.0 * sx;
            outline(commands, visX + padX, y + 23.0, visW - padX * 2.0, height - 46.0, colors::Gold, 1.0);
        }

        // Large center suit emblem scaled horizontally during flip
        if (sx > 0.22)
        {
            drawSuitIcon(commands, { visX + visW * 0.5, y + height * 0.5 }, 14.5, card._suit, ink, sx);
        }

        // Corner ranks and mini pips appear cleanly once card is wide enough
        if (sx > 0.62)
        {
            text(commands, visX + 6.0 * sx, y + 5.0, rank, ink, 14);
            drawSuitIcon(commands, { visX + 13.0 * sx, y + 29.0 }, 4.8, card._suit, ink, sx);

            double brOffset = (rank.size() > 1 ? 23.0 : 16.0) * sx;
            drawSuitIcon(commands, { visX + visW - 13.0 * sx, y + height - 29.0 }, 4.8, card._suit, ink, sx);
            text(commands, visX + visW - brOffset, y + height - 22.0, rank, ink, 14);
        }
    }

    void CasinoView::drawCardBackScaled(std::vector<DrawCommand>& commands, double x, double y, double width, double height, double scaleX)
    {
        const double sx = std::clamp(scaleX, 0.0, 1.0);
        const double visW = std::max(2.0, width * sx);
        const double visX = x + (width - visW) * 0.5;

        // Drop shadow
        rectangle(commands, visX + 3.5 * sx + 0.5, y + 5.0, visW, height, colors::CardShadow);

        if (visW < 8.0)
        {
            rectangle(commands, visX, y, visW, height, colors::CardFace);
            return;
        }

        // Classic white edge + royal navy back
        rectangle(commands, visX, y, visW, height, colors::CardFace);
        double edgeX = std::min(5.0, visW * 0.2);
        rectangle(commands, visX + edgeX, y + 5.0, visW - edgeX * 2.0, height - 10.0, colors::CardBack);

        if (sx > 0.35)
        {
            double goldX = std::min(9.0 * sx, visW * 0.25);
            outline(commands, visX + goldX, y + 9.0, visW - goldX * 2.0, height - 18.0, colors::Gold, 1.0);

            double cx = visX + visW * 0.5;
            double cy = y + height * 0.5;
            double dx = std::max(2.0, (visW - 26.0 * sx) * 0.5);
            double dy = (height - 28.0) * 0.5;

            polygon(commands, {
                { cx, cy - dy },
                { cx + dx, cy },
                { cx, cy + dy },
                { cx - dx, cy }
            }, colors::CardBackPattern);

            polygon(commands, {
                { cx, cy - 13.0 },
                { cx + 10.0 * sx, cy },
                { cx, cy + 13.0 },
                { cx - 10.0 * sx, cy }
            }, colors::Gold);

            if (sx > 0.6)
            {
                circle(commands, { cx, cy }, 3.8 * sx, colors::CardBack);
            }
        }
    }

    void CasinoView::drawCardSlot(std::vector<DrawCommand>& commands, double x, double y, double width, double height)
    {
        rectangle(commands, x, y, width, height, colors::CasinoFeltDark);
        outline(commands, x, y, width, height, colors::SafeZone, 1.0);
    }

    void CasinoView::drawDeckShoe(std::vector<DrawCommand>& commands, Vec2 deckTopLeft, double cardW, double cardH, int cardsRemaining)
    {
        // Recessed shoe holder outline on felt
        rectangle(commands, deckTopLeft._x - 6.0, deckTopLeft._y - 6.0, cardW + 20.0, cardH + 22.0, colors::CasinoFeltDark);
        outline(commands, deckTopLeft._x - 6.0, deckTopLeft._y - 6.0, cardW + 20.0, cardH + 22.0, colors::Gold, 1.0);

        // Stacked deck layers beneath top card for physical depth
        constexpr int Layers = 5;
        for (int i = Layers; i >= 1; --i)
        {
            double ox = deckTopLeft._x + static_cast<double>(i) * 1.6;
            double oy = deckTopLeft._y + static_cast<double>(i) * 1.6;
            rectangle(commands, ox, oy, cardW, cardH, i % 2 == 0 ? colors::LightGray : colors::CardFace);
            outline(commands, ox, oy, cardW, cardH, colors::Border, 1.0);
        }

        // Top face-down card of the shoe
        drawCardBackScaled(commands, deckTopLeft._x, deckTopLeft._y, cardW, cardH, 1.0);

        // Shoe counter label beneath stack
        std::string shoeText = "DECK  " + std::to_string(cardsRemaining);
        text(commands, deckTopLeft._x + 8.0, deckTopLeft._y + cardH + 19.0, shoeText, colors::Gold, 10);
    }

    void CasinoView::collectHandCards(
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
        std::vector<ScheduledCardDraw>& flyingDraws)
    {
        if (cards.empty())
        {
            return;
        }

        const int count = static_cast<int>(cards.size());
        double step = cardW + 12.0;
        if (count > 1)
        {
            double maxStep = (areaWidth - 24.0 - cardW) / static_cast<double>(count - 1);
            step = std::min(step, std::max(28.0, maxStep));
        }

        double totalW = cardW + step * static_cast<double>(count - 1);
        double startX = areaX + (areaWidth - totalW) * 0.5;

        for (int i = 0; i < count; ++i)
        {
            const bool gameShowsFaceDown = hideSecondInGame && i == 1;
            CardRenderState rs = animator.evaluate(isDealer, handIndex, i, gameShowsFaceDown);
            if (!rs._visible)
            {
                continue;
            }

            double targetX = startX + static_cast<double>(i) * step;
            double targetY = cardY;

            double drawX = deckOrigin._x + (targetX - deckOrigin._x) * rs._slideProgress;
            double drawY = deckOrigin._y + (targetY - deckOrigin._y) * rs._slideProgress;

            ScheduledCardDraw item;
            item._card = cards[static_cast<std::size_t>(i)];
            item._x = drawX;
            item._y = drawY;
            item._w = cardW;
            item._h = cardH;
            item._scaleX = rs._scaleX;
            item._showBack = rs._showBack;
            item._inFlight = rs._inFlight;
            item._borderColor = borderColor;

            if (rs._inFlight)
            {
                flyingDraws.push_back(item);
            }
            else
            {
                settledDraws.push_back(item);
            }
        }
    }

    void CasinoView::flushCardDraws(std::vector<DrawCommand>& commands, const std::vector<ScheduledCardDraw>& draws)
    {
        for (const auto& item : draws)
        {
            if (item._showBack)
            {
                drawCardBackScaled(commands, item._x, item._y, item._w, item._h, item._scaleX);
            }
            else
            {
                drawCardFaceScaled(commands, item._x, item._y, item._w, item._h, item._scaleX, item._card, item._borderColor);
            }
        }
    }

    std::string CasinoView::visibleHandTotalLabel(const BlackjackHand& hand, bool isDealer, int handIndex, bool hideSecondInGame, const CasinoAnimator& animator, bool showSoft)
    {
        if (hand._cards.empty())
        {
            return "-";
        }

        if (!animator.isAnimating())
        {
            if (isDealer && hideSecondInGame)
            {
                return std::to_string(hand._cards[0].pointValue()) + " + ?";
            }
            return hand.totalLabel(showSoft);
        }

        BlackjackHand visible;
        bool hasHiddenVisibleCard = false;

        for (std::size_t i = 0; i < hand._cards.size(); ++i)
        {
            bool gameFaceDown = hideSecondInGame && i == 1;
            CardRenderState rs = animator.evaluate(isDealer, handIndex, static_cast<int>(i), gameFaceDown);
            if (!rs._visible)
            {
                continue;
            }

            if (rs._faceRevealed)
            {
                visible._cards.push_back(hand._cards[i]);
            }
            else if (isDealer && i == 1)
            {
                hasHiddenVisibleCard = true;
            }
        }

        if (visible._cards.empty())
        {
            return "-";
        }

        if (isDealer && hasHiddenVisibleCard)
        {
            return std::to_string(visible.total()) + " + ?";
        }

        return visible.totalLabel(showSoft);
    }

    void CasinoView::drawChipStackBadge(std::vector<DrawCommand>& commands, Vec2 center, double radius)
    {
        circle(commands, { center._x, center._y + 4.0 }, radius, colors::ChipBlue);
        circle(commands, { center._x, center._y + 2.0 }, radius, colors::ChipRed);
        circle(commands, center, radius, colors::Gold);
        circle(commands, center, radius - 3.0, colors::CardRed);
        circle(commands, center, radius - 6.0, colors::Gold, false, 1.5);
        circle(commands, center, radius - 8.5, colors::CardFace);
    }

    // =========================================================================
    // Main Compose Entry Point
    // =========================================================================

    void CasinoView::compose(
        double width,
        double height,
        const World& world,
        const BlackjackGame& game,
        const CasinoAnimator& animator,
        const ViewState& state,
        std::vector<DrawCommand>& commands,
        std::vector<HitBox>& buttons)
    {
        const int actualCredits = world.credits();
        const int shownCredits = animator.displayCredits(actualCredits);
        const bool animating = animator.isAnimating();
        const Vec2 mouse = state._mouse;
        const bool mouseDown = state._mouseDown;

        // Fullscreen backdrop
        rectangle(commands, 0.0, 0.0, width, height, colors::DarkPanel);

        // Centered responsive casino frame
        const double panelW = std::min(width - 48.0, 1020.0);
        const double panelH = std::min(height - 36.0, 730.0);
        const double px = (width - panelW) * 0.5;
        const double py = (height - panelH) * 0.5;

        rectangle(commands, px, py, panelW, panelH, colors::Panel);
        outline(commands, px, py, panelW, panelH, colors::Border, 1.0);
        rectangle(commands, px, py, panelW, 3.0, colors::Gold);

        // ---------------- 1. HEADER BAR ----------------
        constexpr double headerH = 68.0;
        rectangle(commands, px + 1.0, py + 3.0, panelW - 2.0, headerH - 3.0, colors::DarkPanel);
        rectangle(commands, px + 1.0, py + headerH, panelW - 2.0, 1.0, colors::Gold);

        text(commands, px + 24.0, py + 13.0, "SOL CASINO  //  BLACKJACK", colors::Gold, 20);
        text(commands, px + 24.0, py + 43.0,
            "Blackjack pays 3:2   |   Dealer stands on 17   |   6-Deck Shoe (" + std::to_string(game.cardsRemaining()) + " cards)",
            colors::Muted, 11);

        double balX = px + panelW - 315.0;
        text(commands, balX, py + 12.0, "PLAYER CREDITS", colors::Muted, 10);
        text(commands, balX, py + 28.0, std::to_string(shownCredits) + " cr", colors::Gold, 22);

        button(commands, buttons, px + panelW - 134.0, py + 19.0, 110.0, 32.0, "Exit Casino", CasinoClose, mouse, mouseDown);

        // ---------------- 2. BLACKJACK FELT TABLE ----------------
        const double tableX = px + 20.0;
        const double tableY = py + headerH + 10.0;
        const double tableW = panelW - 40.0;
        const double deckH = 134.0;
        const double tableH = panelH - headerH - deckH - 28.0;

        // Mahogany rail + gold inlay + emerald felt
        rectangle(commands, tableX, tableY, tableW, tableH, colors::CasinoRail);
        const double feltX = tableX + 8.0;
        const double feltY = tableY + 8.0;
        const double feltW = tableW - 16.0;
        const double feltH = tableH - 16.0;
        rectangle(commands, feltX, feltY, feltW, feltH, colors::CasinoFelt);
        outline(commands, feltX, feltY, feltW, feltH, colors::Gold, 1.0);
        outline(commands, feltX + 8.0, feltY + 8.0, feltW - 16.0, feltH - 16.0, colors::CasinoFeltDark, 1.0);

        const double cardW = 78.0;
        const double cardH = 108.0;

        // ---- Stacked Deck / Shoe Visual (Top-Right Corner of Table) ----
        const Vec2 deckOrigin{ feltX + feltW - cardW - 28.0, feltY + 20.0 };
        drawDeckShoe(commands, deckOrigin, cardW, cardH, game.cardsRemaining());

        // ---- Dealer Area ----
        const double dealerAreaW = feltW - 150.0; // Leave top-right clear for deck shoe
        const double dealerHeaderW = 240.0;
        const double dealerHeaderX = feltX + (feltW - dealerHeaderW) * 0.5;
        const double dealerHeaderY = feltY + 12.0;
        rectangle(commands, dealerHeaderX, dealerHeaderY, dealerHeaderW, 26.0, colors::CasinoFeltDark);
        outline(commands, dealerHeaderX, dealerHeaderY, dealerHeaderW, 26.0, colors::Gold, 1.0);

        std::string dealerTotalStr = visibleHandTotalLabel(game.dealerHand(), true, 0, game.dealerHoleHidden(), animator, false);
        std::string dealerLabel = "DEALER   TOTAL: " + dealerTotalStr;
        std::uint32_t dealerLabelColor = colors::Gold;

        if (!animating && !game.dealerHoleHidden())
        {
            if (game.dealerHand().isBust())
            {
                dealerLabel = "DEALER   BUST (" + std::to_string(game.dealerHand().total()) + ")";
                dealerLabelColor = colors::Red;
            }
            else if (game.dealerHand().isNaturalBlackjack())
            {
                dealerLabel = "DEALER   BLACKJACK (21)";
            }
        }
        text(commands, dealerHeaderX + 16.0, dealerHeaderY + 5.0, dealerLabel, dealerLabelColor, 12);

        const double dealerCardY = feltY + 46.0;

        // Collect all cards so sliding/flipping cards render cleanly on top of table & settled cards
        std::vector<ScheduledCardDraw> settledDraws;
        std::vector<ScheduledCardDraw> flyingDraws;

        if (game.dealerHand()._cards.empty())
        {
            double slotStart = feltX + (feltW - (cardW * 2.0 + 14.0)) * 0.5;
            drawCardSlot(commands, slotStart, dealerCardY, cardW, cardH);
            drawCardSlot(commands, slotStart + cardW + 14.0, dealerCardY, cardW, cardH);
        }
        else
        {
            collectHandCards(
                game.dealerHand()._cards,
                true,
                0,
                game.dealerHoleHidden(),
                animator,
                deckOrigin,
                feltX + 75.0,
                dealerAreaW,
                dealerCardY,
                cardW,
                cardH,
                colors::Border,
                settledDraws,
                flyingDraws);
        }

        // ---- Center Result / Status Banner ----
        const double bannerY = feltY + 168.0;
        const double bannerW = std::min(feltW - 80.0, 660.0);
        const double bannerX = feltX + (feltW - bannerW) * 0.5;
        const double bannerH = 36.0;

        line(commands, { feltX + 24.0, bannerY + bannerH * 0.5 }, { bannerX - 12.0, bannerY + bannerH * 0.5 }, colors::SafeZone, 1.0);
        line(commands, { bannerX + bannerW + 12.0, bannerY + bannerH * 0.5 }, { feltX + feltW - 24.0, bannerY + bannerH * 0.5 }, colors::SafeZone, 1.0);

        std::uint32_t bannerBg = colors::CasinoFeltDark;
        std::uint32_t bannerBorder = colors::Gold;
        std::uint32_t bannerText = colors::Text;
        std::string statusText = animating ? animator.phaseLabel() : game.statusMessage();

        if (!animating && game.phase() == BlackjackPhase::RoundOver)
        {
            if (game.lastNetDelta() > 0)
            {
                bannerBg = colors::Active;
                bannerBorder = colors::Green;
                bannerText = colors::White;
            }
            else if (game.lastNetDelta() < 0)
            {
                bannerBg = colors::DangerZone;
                bannerBorder = colors::Red;
                bannerText = colors::White;
            }
            else
            {
                bannerBg = colors::Button;
                bannerBorder = colors::Gold;
                bannerText = colors::Gold;
            }
        }
        else if (animating)
        {
            bannerText = colors::Gold;
        }

        rectangle(commands, bannerX, bannerY, bannerW, bannerH, bannerBg);
        outline(commands, bannerX, bannerY, bannerW, bannerH, bannerBorder, 1.5);

        double approxStatusW = static_cast<double>(statusText.size()) * 7.6;
        double statusX = bannerX + std::max(14.0, (bannerW - approxStatusW) * 0.5);
        text(commands, statusX, bannerY + 9.0, statusText, bannerText, 13);

        // ---- Player Hands Area ----
        const double playerAreaY = feltY + 218.0;
        const double playerAreaH = feltH - 232.0;
        const auto& hands = game.playerHands();

        if (hands.empty())
        {
            const double boxW = 480.0;
            const double boxX = feltX + (feltW - boxW) * 0.5;
            rectangle(commands, boxX, playerAreaY, boxW, playerAreaH, colors::CasinoFeltDark);
            outline(commands, boxX, playerAreaY, boxW, playerAreaH, colors::SafeZone, 1.0);

            text(commands, boxX + 20.0, playerAreaY + 12.0, "PLAYER HAND", colors::Text, 13);
            text(commands, boxX + boxW - 150.0, playerAreaY + 12.0, "WAGER: " + std::to_string(game.pendingBet()) + " cr", colors::Gold, 13);

            double slotStart = boxX + (boxW - (cardW * 2.0 + 14.0)) * 0.5;
            double slotY = playerAreaY + 46.0;
            drawCardSlot(commands, slotStart, slotY, cardW, cardH);
            drawCardSlot(commands, slotStart + cardW + 14.0, slotY, cardW, cardH);

            text(commands, boxX + 100.0, playerAreaY + playerAreaH - 32.0,
                actualCredits > 0 ? "Click casino chips below to build your wager and press Deal." : "Out of credits! Exit to trade or complete contracts.",
                actualCredits > 0 ? colors::Muted : colors::Red, 11);
        }
        else
        {
            const bool isSplit = hands.size() > 1;
            const double gap = 20.0;
            const double boxW = isSplit ? (feltW - 40.0 - gap) * 0.5 : std::min(feltW - 40.0, 560.0);
            const double totalBoxesW = isSplit ? (boxW * 2.0 + gap) : boxW;
            const double startBoxX = feltX + (feltW - totalBoxesW) * 0.5;
            const double pCardW = isSplit ? 74.0 : cardW;
            const double pCardH = isSplit ? 102.0 : cardH;

            for (std::size_t i = 0; i < hands.size(); ++i)
            {
                const auto& hand = hands[i];
                const double bx = startBoxX + static_cast<double>(i) * (boxW + gap);
                const bool isActive = (!animating && game.phase() == BlackjackPhase::PlayerTurn && static_cast<int>(i) == game.activeHandIndex());

                std::uint32_t frameBorder = colors::SafeZone;
                double borderThickness = 1.0;
                if (isActive)
                {
                    frameBorder = colors::Gold;
                    borderThickness = 2.0;
                }
                else if (!animating)
                {
                    if (hand._outcome == HandOutcome::Win || hand._outcome == HandOutcome::Blackjack)
                    {
                        frameBorder = colors::Green;
                        borderThickness = 2.0;
                    }
                    else if (hand._outcome == HandOutcome::Lose || hand._outcome == HandOutcome::Bust)
                    {
                        frameBorder = colors::Red;
                        borderThickness = 1.5;
                    }
                    else if (hand._outcome == HandOutcome::Push)
                    {
                        frameBorder = colors::Gold;
                        borderThickness = 1.5;
                    }
                }

                rectangle(commands, bx, playerAreaY, boxW, playerAreaH, colors::CasinoFeltDark);
                outline(commands, bx, playerAreaY, boxW, playerAreaH, frameBorder, borderThickness);

                std::string title = isSplit ? ("HAND " + std::to_string(i + 1)) : "PLAYER";
                if (hand._doubled)
                {
                    title += " (2x)";
                }
                if (isActive)
                {
                    title += "  [ACTIVE]";
                }

                text(commands, bx + 16.0, playerAreaY + 10.0, title, isActive ? colors::Gold : colors::Text, 12);

                std::string totalVal = visibleHandTotalLabel(hand, false, static_cast<int>(i), false, animator, isActive);
                std::string totalStr = "TOTAL: " + totalVal;
                std::uint32_t totalColor = (!animating && hand.isBust()) ? colors::Red : colors::LightCyan;
                text(commands, bx + boxW * 0.5 - 38.0, playerAreaY + 10.0, totalStr, totalColor, 12);

                std::string betStr = "BET: " + std::to_string(hand._bet) + " cr";
                text(commands, bx + boxW - 118.0, playerAreaY + 10.0, betStr, colors::Gold, 12);

                double pCardY = playerAreaY + 42.0;
                collectHandCards(
                    hand._cards,
                    false,
                    static_cast<int>(i),
                    false,
                    animator,
                    deckOrigin,
                    bx,
                    boxW,
                    pCardY,
                    pCardW,
                    pCardH,
                    isActive ? colors::Gold : colors::Border,
                    settledDraws,
                    flyingDraws);

                if (!animating && hand._outcome != HandOutcome::None)
                {
                    std::string tag;
                    std::uint32_t tagColor = colors::Text;
                    switch (hand._outcome)
                    {
                    case HandOutcome::Blackjack:
                        tag = "BLACKJACK  +" + std::to_string(hand._payout - hand._bet) + " cr";
                        tagColor = colors::Gold;
                        break;
                    case HandOutcome::Win:
                        tag = "WIN  +" + std::to_string(hand._bet) + " cr";
                        tagColor = colors::Green;
                        break;
                    case HandOutcome::Push:
                        tag = "PUSH  (BET RETURNED)";
                        tagColor = colors::Gold;
                        break;
                    case HandOutcome::Bust:
                        tag = "BUST  -" + std::to_string(hand._bet) + " cr";
                        tagColor = colors::Red;
                        break;
                    case HandOutcome::Lose:
                        tag = "LOSE  -" + std::to_string(hand._bet) + " cr";
                        tagColor = colors::Red;
                        break;
                    default:
                        break;
                    }

                    double approxTagW = static_cast<double>(tag.size()) * 7.2;
                    text(commands, bx + (boxW - approxTagW) * 0.5, playerAreaY + playerAreaH - 26.0, tag, tagColor, 12);
                }
            }
        }

        // Flush settled cards first, then active sliding/flipping cards on top
        flushCardDraws(commands, settledDraws);
        flushCardDraws(commands, flyingDraws);

        // ---------------- 3. BOTTOM CONTROL DECK ----------------
        const double deckX = px + 20.0;
        const double deckY = tableY + tableH + 10.0;
        const double deckW = tableW;

        rectangle(commands, deckX, deckY, deckW, deckH, colors::DarkPanel);
        outline(commands, deckX, deckY, deckW, deckH, colors::Border, 1.0);

        // Row 1: Current bet badge + Circular Casino Chip Betting Buttons
        const double chipRowCenterY = deckY + 33.0;
        drawChipStackBadge(commands, { deckX + 28.0, chipRowCenterY - 1.0 }, 13.0);

        int displayedBet = game.canChangeBet() ? game.pendingBet() : game.totalWagered();
        std::string betHeading = game.canChangeBet() ? "BET: " : "IN PLAY: ";
        text(commands, deckX + 50.0, chipRowCenterY - 9.0, betHeading + std::to_string(displayedBet) + " cr", colors::Gold, 16);

        const bool betEditable = !animating && game.canChangeBet();
        const int pending = game.pendingBet();
        const int remainingCredits = std::max(0, actualCredits - pending);

        constexpr double chipRadius = 23.0;
        constexpr double chipSpacing = 58.0;
        double chipCenterX = deckX + 274.0;

        chipButton(commands, buttons, { chipCenterX, chipRowCenterY }, chipRadius, "+10",   colors::ChipBlue,   colors::CardFace, CasinoBetPlus10,   mouse, mouseDown, betEditable && remainingCredits >= 10);
        chipCenterX += chipSpacing;
        chipButton(commands, buttons, { chipCenterX, chipRowCenterY }, chipRadius, "+50",   colors::ChipRed,    colors::CardFace, CasinoBetPlus50,   mouse, mouseDown, betEditable && remainingCredits >= 50);
        chipCenterX += chipSpacing;
        chipButton(commands, buttons, { chipCenterX, chipRowCenterY }, chipRadius, "+100",  colors::ChipGreen,  colors::CardFace, CasinoBetPlus100,  mouse, mouseDown, betEditable && remainingCredits >= 100);
        chipCenterX += chipSpacing;
        chipButton(commands, buttons, { chipCenterX, chipRowCenterY }, chipRadius, "+500",  colors::ChipPurple, colors::CardFace, CasinoBetPlus500,  mouse, mouseDown, betEditable && remainingCredits >= 500);
        chipCenterX += chipSpacing;
        chipButton(commands, buttons, { chipCenterX, chipRowCenterY }, chipRadius, "+1000", colors::ChipBlack,  colors::Gold,     CasinoBetPlus1000, mouse, mouseDown, betEditable && remainingCredits >= 1000);

        // Quick bet utility buttons right beside the chips
        double utilX = chipCenterX + chipRadius + 24.0;
        const double utilY = chipRowCenterY - 15.0;
        button(commands, buttons, utilX, utilY, 64.0, 30.0, "-10", CasinoBetMinus10, mouse, mouseDown, false, betEditable && pending > 0);
        utilX += 72.0;
        button(commands, buttons, utilX, utilY, 72.0, 30.0, "Clear", CasinoBetClear, mouse, mouseDown, false, betEditable && pending > 0);
        utilX += 80.0;
        button(commands, buttons, utilX, utilY, 82.0, 30.0, "All-In", CasinoBetMax, mouse, mouseDown, false, betEditable && actualCredits > 0 && pending < actualCredits);

        // Row 2: Main Blackjack action buttons (locked during active card animations)
        const double row2Y = deckY + 68.0;
        double actX = deckX + 16.0;
        constexpr double actGap = 10.0;

        const bool canDealNow = !animating && game.canDeal(actualCredits);
        button(commands, buttons, actX, row2Y, 126.0, 32.0, game.phase() == BlackjackPhase::RoundOver ? "New Hand" : "Deal", CasinoDeal, mouse, mouseDown, canDealNow, canDealNow);
        actX += 126.0 + actGap;
        button(commands, buttons, actX, row2Y, 114.0, 32.0, "Hit", CasinoHit, mouse, mouseDown, false, !animating && game.canHit());
        actX += 114.0 + actGap;
        button(commands, buttons, actX, row2Y, 114.0, 32.0, "Stand", CasinoStand, mouse, mouseDown, false, !animating && game.canStand());
        actX += 114.0 + actGap;
        button(commands, buttons, actX, row2Y, 126.0, 32.0, "Double", CasinoDouble, mouse, mouseDown, false, !animating && game.canDouble(actualCredits));
        actX += 126.0 + actGap;
        button(commands, buttons, actX, row2Y, 114.0, 32.0, "Split", CasinoSplit, mouse, mouseDown, false, !animating && game.canSplit(actualCredits));

        button(commands, buttons, deckX + deckW - 146.0, row2Y, 130.0, 32.0, "Exit to Game", CasinoClose, mouse, mouseDown);

        // Row 3: Compact keyboard legend
        text(commands, deckX + 16.0, deckY + 109.0,
            "Shortcuts:   SPACE Deal     H Hit     S Stand     D Double     P Split     ESC Exit Casino",
            colors::Muted, 11);
    }
}
