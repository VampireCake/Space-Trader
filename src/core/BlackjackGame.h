#pragma once

#include <cstdint>
#include <random>
#include <string>
#include <vector>

namespace space
{
    class World;

    enum class CardSuit
    {
        Spades,
        Hearts,
        Diamonds,
        Clubs
    };

    enum class CardRank
    {
        Ace = 1,
        Two,
        Three,
        Four,
        Five,
        Six,
        Seven,
        Eight,
        Nine,
        Ten,
        Jack,
        Queen,
        King
    };

    struct Card
    {
        CardRank _rank = CardRank::Ace;
        CardSuit _suit = CardSuit::Spades;

        int pointValue() const;
        const char* rankLabel() const;
        bool isRed() const;
    };

    enum class HandOutcome
    {
        None,
        Win,
        Blackjack,
        Push,
        Lose,
        Bust
    };

    struct BlackjackHand
    {
        std::vector<Card> _cards;
        int _bet = 0;
        bool _stood = false;
        bool _doubled = false;
        bool _fromSplit = false;
        HandOutcome _outcome = HandOutcome::None;
        int _payout = 0;

        int total() const;
        bool isSoft() const;
        bool isBust() const;
        bool isNaturalBlackjack() const;
        std::string totalLabel(bool showSoft = true) const;
    };

    enum class BlackjackPhase
    {
        Betting,
        PlayerTurn,
        RoundOver
    };

    class BlackjackGame
    {
    public:
        static constexpr int DeckCount = 6;
        static constexpr int ReshuffleThreshold = 52;
        static constexpr int DefaultBet = 50;
        static constexpr int MinimumBet = 10;

        BlackjackGame();
        explicit BlackjackGame(std::uint32_t seed);

        void reset();
        void syncCredits(int availableCredits);

        // Bet selection (validated against available player credits)
        void setBet(int amount, int availableCredits);
        void adjustBet(int delta, int availableCredits);
        void clearBet();
        void maxBet(int availableCredits);

        // Round actions (modify real in-game credits in World)
        bool deal(World& world);
        bool hit(World& world);
        bool stand(World& world);
        bool doubleDown(World& world);
        bool split(World& world);

        // State queries for UI
        BlackjackPhase phase() const;
        const BlackjackHand& dealerHand() const;
        bool dealerHoleHidden() const;
        int visibleDealerTotal() const;
        std::string visibleDealerTotalLabel() const;
        const std::vector<BlackjackHand>& playerHands() const;
        int activeHandIndex() const;
        int pendingBet() const;
        int totalWagered() const;
        int lastNetDelta() const;
        int cardsRemaining() const;
        const std::string& statusMessage() const;

        bool canChangeBet() const;
        bool canDeal(int availableCredits) const;
        bool canHit() const;
        bool canStand() const;
        bool canDouble(int availableCredits) const;
        bool canSplit(int availableCredits) const;

        // Exposed for deterministic testing if needed
        void setCustomShoe(std::vector<Card> shoeBackToFront);

    private:
        std::mt19937 _rng;
        std::vector<Card> _shoe;
        BlackjackPhase _phase = BlackjackPhase::Betting;
        BlackjackHand _dealerHand;
        std::vector<BlackjackHand> _playerHands;
        int _activeHand = 0;
        bool _dealerHoleHidden = false;
        int _pendingBet = DefaultBet;
        int _lastNetDelta = 0;
        bool _customShoe = false;
        std::string _status = "Place your bet and press Deal.";

        void buildShoe();
        Card drawCard();
        void advanceHandOrFinish(World& world);
        void finishDealerAndSettle(World& world);
        void clampPendingBet(int availableCredits);
    };
}
