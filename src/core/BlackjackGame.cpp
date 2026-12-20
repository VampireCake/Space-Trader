#include "BlackjackGame.h"
#include "World.h"

#include <algorithm>
#include <array>

namespace space
{
    int Card::pointValue() const
    {
        switch (_rank)
        {
        case CardRank::Ace:
            return 11;
        case CardRank::Jack:
        case CardRank::Queen:
        case CardRank::King:
            return 10;
        default:
            return static_cast<int>(_rank);
        }
    }

    const char* Card::rankLabel() const
    {
        switch (_rank)
        {
        case CardRank::Ace:   return "A";
        case CardRank::Two:   return "2";
        case CardRank::Three: return "3";
        case CardRank::Four:  return "4";
        case CardRank::Five:  return "5";
        case CardRank::Six:   return "6";
        case CardRank::Seven: return "7";
        case CardRank::Eight: return "8";
        case CardRank::Nine:  return "9";
        case CardRank::Ten:   return "10";
        case CardRank::Jack:  return "J";
        case CardRank::Queen: return "Q";
        case CardRank::King:  return "K";
        }
        return "?";
    }

    bool Card::isRed() const
    {
        return _suit == CardSuit::Hearts || _suit == CardSuit::Diamonds;
    }

    int BlackjackHand::total() const
    {
        int sum = 0;
        int aces = 0;
        for (const auto& card : _cards)
        {
            if (card._rank == CardRank::Ace)
            {
                sum += 11;
                ++aces;
            }
            else
            {
                sum += card.pointValue();
            }
        }

        while (sum > 21 && aces > 0)
        {
            sum -= 10;
            --aces;
        }

        return sum;
    }

    bool BlackjackHand::isSoft() const
    {
        int sum = 0;
        int aces = 0;
        for (const auto& card : _cards)
        {
            if (card._rank == CardRank::Ace)
            {
                sum += 11;
                ++aces;
            }
            else
            {
                sum += card.pointValue();
            }
        }

        while (sum > 21 && aces > 0)
        {
            sum -= 10;
            --aces;
        }

        return aces > 0;
    }

    bool BlackjackHand::isBust() const
    {
        return total() > 21;
    }

    bool BlackjackHand::isNaturalBlackjack() const
    {
        return !_fromSplit && _cards.size() == 2 && total() == 21;
    }

    std::string BlackjackHand::totalLabel(bool showSoft) const
    {
        if (_cards.empty())
        {
            return "-";
        }

        int value = total();
        if (showSoft && isSoft() && value < 21)
        {
            return std::to_string(value - 10) + "/" + std::to_string(value);
        }

        return std::to_string(value);
    }

    BlackjackGame::BlackjackGame()
    {
        std::random_device device;
        std::seed_seq seed{device(), device(), device(), device()};
        _rng.seed(seed);
        buildShoe();
    }

    BlackjackGame::BlackjackGame(std::uint32_t seed)
        : _rng(seed)
    {
        buildShoe();
    }

    void BlackjackGame::buildShoe()
    {
        _customShoe = false;
        _shoe.clear();
        _shoe.reserve(static_cast<std::size_t>(DeckCount * 52));

        constexpr std::array<CardSuit, 4> suits = {
            CardSuit::Spades, CardSuit::Hearts, CardSuit::Diamonds, CardSuit::Clubs
        };

        for (int deck = 0; deck < DeckCount; ++deck)
        {
            for (CardSuit suit : suits)
            {
                for (int r = static_cast<int>(CardRank::Ace); r <= static_cast<int>(CardRank::King); ++r)
                {
                    _shoe.push_back(Card{static_cast<CardRank>(r), suit});
                }
            }
        }

        std::shuffle(_shoe.begin(), _shoe.end(), _rng);
    }

    Card BlackjackGame::drawCard()
    {
        if (_shoe.empty())
        {
            buildShoe();
        }

        Card card = _shoe.back();
        _shoe.pop_back();
        return card;
    }

    void BlackjackGame::setCustomShoe(std::vector<Card> shoeBackToFront)
    {
        _shoe = std::move(shoeBackToFront);
        _customShoe = true;
    }

    void BlackjackGame::reset()
    {
        _phase = BlackjackPhase::Betting;
        _dealerHand = {};
        _playerHands.clear();
        _activeHand = 0;
        _dealerHoleHidden = false;
        _pendingBet = DefaultBet;
        _lastNetDelta = 0;
        _status = "Place your bet and press Deal.";
    }

    void BlackjackGame::clampPendingBet(int availableCredits)
    {
        if (availableCredits <= 0)
        {
            _pendingBet = 0;
            return;
        }

        if (_pendingBet > availableCredits)
        {
            _pendingBet = availableCredits;
        }
        else if (_pendingBet < 0)
        {
            _pendingBet = 0;
        }
    }

    void BlackjackGame::syncCredits(int availableCredits)
    {
        if (!canChangeBet())
        {
            return;
        }

        if (availableCredits <= 0)
        {
            _pendingBet = 0;
            if (_phase == BlackjackPhase::Betting)
            {
                _status = "Insufficient credits to wager. Exit to earn more credits.";
            }
            return;
        }

        if (_pendingBet == 0)
        {
            _pendingBet = std::min(DefaultBet, availableCredits);
        }
        else
        {
            clampPendingBet(availableCredits);
        }

        if (_phase == BlackjackPhase::Betting)
        {
            _status = "Place your bet and press Deal.";
        }
    }

    void BlackjackGame::setBet(int amount, int availableCredits)
    {
        if (!canChangeBet())
        {
            return;
        }

        _pendingBet = std::clamp(amount, 0, std::max(0, availableCredits));
        if (_phase == BlackjackPhase::RoundOver)
        {
            _status = _pendingBet > 0
                ? "Bet set to " + std::to_string(_pendingBet) + " cr. Press Deal for next hand."
                : "Select chips to place a bet.";
        }
        else
        {
            _status = _pendingBet > 0
                ? "Bet set to " + std::to_string(_pendingBet) + " cr. Press Deal."
                : "Select chips to place a bet.";
        }
    }

    void BlackjackGame::adjustBet(int delta, int availableCredits)
    {
        if (!canChangeBet())
        {
            return;
        }

        int target = _pendingBet + delta;
        if (delta > 0 && _pendingBet >= availableCredits && availableCredits > 0)
        {
            _status = "Maximum bet reached (" + std::to_string(availableCredits) + " cr).";
            return;
        }

        setBet(target, availableCredits);
    }

    void BlackjackGame::clearBet()
    {
        if (!canChangeBet())
        {
            return;
        }

        _pendingBet = 0;
        _status = "Bet cleared. Choose chips to wager.";
    }

    void BlackjackGame::maxBet(int availableCredits)
    {
        if (!canChangeBet())
        {
            return;
        }

        setBet(availableCredits, availableCredits);
    }

    bool BlackjackGame::canChangeBet() const
    {
        return _phase == BlackjackPhase::Betting || _phase == BlackjackPhase::RoundOver;
    }

    bool BlackjackGame::canDeal(int availableCredits) const
    {
        return canChangeBet() && _pendingBet > 0 && _pendingBet <= availableCredits;
    }

    bool BlackjackGame::canHit() const
    {
        if (_phase != BlackjackPhase::PlayerTurn || _activeHand < 0 || _activeHand >= static_cast<int>(_playerHands.size()))
        {
            return false;
        }

        const auto& hand = _playerHands[_activeHand];
        return !hand._stood && !hand.isBust() && hand.total() < 21;
    }

    bool BlackjackGame::canStand() const
    {
        if (_phase != BlackjackPhase::PlayerTurn || _activeHand < 0 || _activeHand >= static_cast<int>(_playerHands.size()))
        {
            return false;
        }

        const auto& hand = _playerHands[_activeHand];
        return !hand._stood && !hand.isBust();
    }

    bool BlackjackGame::canDouble(int availableCredits) const
    {
        if (!canHit())
        {
            return false;
        }

        const auto& hand = _playerHands[_activeHand];
        return hand._cards.size() == 2 && hand._bet > 0 && availableCredits >= hand._bet;
    }

    bool BlackjackGame::canSplit(int availableCredits) const
    {
        if (_phase != BlackjackPhase::PlayerTurn || _playerHands.size() != 1 || _activeHand != 0)
        {
            return false;
        }

        const auto& hand = _playerHands[0];
        if (hand._cards.size() != 2 || hand._stood || hand._bet <= 0 || availableCredits < hand._bet)
        {
            return false;
        }

        return hand._cards[0].pointValue() == hand._cards[1].pointValue();
    }

    bool BlackjackGame::deal(World& world)
    {
        if (!canDeal(world.credits()))
        {
            if (world.credits() <= 0)
            {
                _status = "No credits available. Exit to trade or complete contracts.";
            }
            else if (_pendingBet <= 0)
            {
                _status = "Place a bet before dealing.";
            }
            else
            {
                _pendingBet = world.credits();
                _status = "Bet exceeded balance and was clamped to " + std::to_string(_pendingBet) + " cr.";
            }
            return false;
        }

        if (!_customShoe && static_cast<int>(_shoe.size()) < ReshuffleThreshold)
        {
            buildShoe();
        }

        int wager = _pendingBet;
        if (!world.adjustCredits(-wager))
        {
            _status = "Insufficient credits for that bet.";
            return false;
        }

        _dealerHand = {};
        _playerHands.clear();
        _activeHand = 0;
        _lastNetDelta = 0;

        BlackjackHand initialHand;
        initialHand._bet = wager;

        // Standard dealing order: player, dealer (up), player, dealer (hole)
        initialHand._cards.push_back(drawCard());
        _dealerHand._cards.push_back(drawCard());
        initialHand._cards.push_back(drawCard());
        _dealerHand._cards.push_back(drawCard());

        _playerHands.push_back(std::move(initialHand));
        _dealerHoleHidden = true;

        bool playerBJ = _playerHands[0].isNaturalBlackjack();
        bool dealerBJ = _dealerHand.isNaturalBlackjack();

        if (playerBJ || dealerBJ)
        {
            _dealerHoleHidden = false;
            _phase = BlackjackPhase::RoundOver;

            auto& hand = _playerHands[0];
            if (playerBJ && dealerBJ)
            {
                hand._outcome = HandOutcome::Push;
                hand._payout = wager;
                world.adjustCredits(hand._payout);
                _lastNetDelta = 0;
                _status = "Both have Blackjack! Push - bet returned.";
            }
            else if (playerBJ)
            {
                hand._outcome = HandOutcome::Blackjack;
                int profit = (wager * 3) / 2;
                hand._payout = wager + profit;
                world.adjustCredits(hand._payout);
                _lastNetDelta = profit;
                _status = "BLACKJACK! Pays 3:2 (+" + std::to_string(profit) + " cr).";
            }
            else
            {
                hand._outcome = HandOutcome::Lose;
                hand._payout = 0;
                _lastNetDelta = -wager;
                _status = "Dealer has Blackjack. You lost " + std::to_string(wager) + " cr.";
            }

            clampPendingBet(world.credits());
            return true;
        }

        _phase = BlackjackPhase::PlayerTurn;
        _status = "Your turn: Hit, Stand, Double" + std::string(canSplit(world.credits()) ? ", or Split." : ".");
        return true;
    }

    bool BlackjackGame::hit(World& world)
    {
        if (!canHit())
        {
            return false;
        }

        auto& hand = _playerHands[_activeHand];
        hand._cards.push_back(drawCard());

        if (hand.isBust())
        {
            hand._outcome = HandOutcome::Bust;
            hand._stood = true;
            advanceHandOrFinish(world);
        }
        else if (hand.total() == 21)
        {
            hand._stood = true;
            advanceHandOrFinish(world);
        }
        else
        {
            if (_playerHands.size() > 1)
            {
                _status = "Hand " + std::to_string(_activeHand + 1) + ": total " + hand.totalLabel() + ". Hit or Stand.";
            }
            else
            {
                _status = "Total " + hand.totalLabel() + ". Hit or Stand.";
            }
        }

        return true;
    }

    bool BlackjackGame::stand(World& world)
    {
        if (!canStand())
        {
            return false;
        }

        _playerHands[_activeHand]._stood = true;
        advanceHandOrFinish(world);
        return true;
    }

    bool BlackjackGame::doubleDown(World& world)
    {
        if (!canDouble(world.credits()))
        {
            return false;
        }

        auto& hand = _playerHands[_activeHand];
        int extraBet = hand._bet;
        if (!world.adjustCredits(-extraBet))
        {
            _status = "Not enough credits to Double Down.";
            return false;
        }

        hand._bet += extraBet;
        hand._doubled = true;
        hand._cards.push_back(drawCard());
        hand._stood = true;
        if (hand.isBust())
        {
            hand._outcome = HandOutcome::Bust;
        }

        advanceHandOrFinish(world);
        return true;
    }

    bool BlackjackGame::split(World& world)
    {
        if (!canSplit(world.credits()))
        {
            return false;
        }

        int wager = _playerHands[0]._bet;
        if (!world.adjustCredits(-wager))
        {
            _status = "Not enough credits to Split.";
            return false;
        }

        Card firstCard = _playerHands[0]._cards[0];
        Card secondCard = _playerHands[0]._cards[1];

        BlackjackHand hand1;
        hand1._bet = wager;
        hand1._fromSplit = true;
        hand1._cards.push_back(firstCard);
        hand1._cards.push_back(drawCard());

        BlackjackHand hand2;
        hand2._bet = wager;
        hand2._fromSplit = true;
        hand2._cards.push_back(secondCard);
        hand2._cards.push_back(drawCard());

        _playerHands.clear();
        _playerHands.push_back(std::move(hand1));
        _playerHands.push_back(std::move(hand2));
        _activeHand = 0;

        // Auto-stand any split hand that immediately totals 21
        if (_playerHands[0].total() == 21)
        {
            _playerHands[0]._stood = true;
            advanceHandOrFinish(world);
            return true;
        }

        _status = "Hands split! Playing Hand 1.";
        return true;
    }

    void BlackjackGame::advanceHandOrFinish(World& world)
    {
        while (_activeHand < static_cast<int>(_playerHands.size()))
        {
            auto& hand = _playerHands[_activeHand];
            if (!hand._stood && !hand.isBust())
            {
                if (hand.total() == 21)
                {
                    hand._stood = true;
                }
                else
                {
                    _status = "Playing Hand " + std::to_string(_activeHand + 1) + " (total " + hand.totalLabel() + ").";
                    return;
                }
            }
            ++_activeHand;
        }

        finishDealerAndSettle(world);
    }

    void BlackjackGame::finishDealerAndSettle(World& world)
    {
        _dealerHoleHidden = false;
        _phase = BlackjackPhase::RoundOver;

        bool anyLiveHand = false;
        for (const auto& hand : _playerHands)
        {
            if (!hand.isBust())
            {
                anyLiveHand = true;
                break;
            }
        }

        if (anyLiveHand)
        {
            while (_dealerHand.total() < 17)
            {
                _dealerHand._cards.push_back(drawCard());
            }
        }

        int dealerTotal = _dealerHand.total();
        bool dealerBust = _dealerHand.isBust();

        int totalWager = 0;
        int totalPayout = 0;

        for (auto& hand : _playerHands)
        {
            totalWager += hand._bet;
            if (hand.isBust())
            {
                hand._outcome = HandOutcome::Bust;
                hand._payout = 0;
            }
            else if (dealerBust || hand.total() > dealerTotal)
            {
                hand._outcome = HandOutcome::Win;
                hand._payout = hand._bet * 2;
            }
            else if (hand.total() == dealerTotal)
            {
                hand._outcome = HandOutcome::Push;
                hand._payout = hand._bet;
            }
            else
            {
                hand._outcome = HandOutcome::Lose;
                hand._payout = 0;
            }

            totalPayout += hand._payout;
        }

        if (totalPayout > 0)
        {
            world.adjustCredits(totalPayout);
        }

        _lastNetDelta = totalPayout - totalWager;

        if (_playerHands.size() == 1)
        {
            const auto& hand = _playerHands[0];
            switch (hand._outcome)
            {
            case HandOutcome::Win:
                _status = (dealerBust ? "Dealer busts! You win +" : "You win +") + std::to_string(hand._bet) + " cr.";
                break;
            case HandOutcome::Push:
                _status = "Push (" + std::to_string(dealerTotal) + "). Bet of " + std::to_string(hand._bet) + " cr returned.";
                break;
            case HandOutcome::Bust:
                _status = "Bust (" + std::to_string(hand.total()) + ")! Lost " + std::to_string(hand._bet) + " cr.";
                break;
            case HandOutcome::Lose:
                _status = "Dealer wins (" + std::to_string(dealerTotal) + " vs " + std::to_string(hand.total()) + "). Lost " + std::to_string(hand._bet) + " cr.";
                break;
            default:
                break;
            }
        }
        else
        {
            auto outcomeTag = [](const BlackjackHand& hand) -> std::string
            {
                switch (hand._outcome)
                {
                case HandOutcome::Win:  return "WIN";
                case HandOutcome::Push: return "PUSH";
                case HandOutcome::Bust: return "BUST";
                case HandOutcome::Lose: return "LOSE";
                default:                return "-";
                }
            };

            std::string netStr = _lastNetDelta > 0
                ? "+" + std::to_string(_lastNetDelta) + " cr"
                : std::to_string(_lastNetDelta) + " cr";

            _status = "Hand 1: " + outcomeTag(_playerHands[0]) + "  |  Hand 2: " + outcomeTag(_playerHands[1]) + "  (Net " + netStr + ")";
        }

        clampPendingBet(world.credits());
    }

    BlackjackPhase BlackjackGame::phase() const
    {
        return _phase;
    }

    const BlackjackHand& BlackjackGame::dealerHand() const
    {
        return _dealerHand;
    }

    bool BlackjackGame::dealerHoleHidden() const
    {
        return _dealerHoleHidden;
    }

    int BlackjackGame::visibleDealerTotal() const
    {
        if (_dealerHand._cards.empty())
        {
            return 0;
        }

        if (_dealerHoleHidden)
        {
            return _dealerHand._cards[0].pointValue();
        }

        return _dealerHand.total();
    }

    std::string BlackjackGame::visibleDealerTotalLabel() const
    {
        if (_dealerHand._cards.empty())
        {
            return "-";
        }

        if (_dealerHoleHidden)
        {
            return std::to_string(_dealerHand._cards[0].pointValue()) + " + ?";
        }

        return _dealerHand.totalLabel(false);
    }

    const std::vector<BlackjackHand>& BlackjackGame::playerHands() const
    {
        return _playerHands;
    }

    int BlackjackGame::activeHandIndex() const
    {
        return _activeHand;
    }

    int BlackjackGame::pendingBet() const
    {
        return _pendingBet;
    }

    int BlackjackGame::totalWagered() const
    {
        if (_playerHands.empty())
        {
            return _pendingBet;
        }

        int total = 0;
        for (const auto& hand : _playerHands)
        {
            total += hand._bet;
        }
        return total;
    }

    int BlackjackGame::lastNetDelta() const
    {
        return _lastNetDelta;
    }

    int BlackjackGame::cardsRemaining() const
    {
        return static_cast<int>(_shoe.size());
    }

    const std::string& BlackjackGame::statusMessage() const
    {
        return _status;
    }
}
