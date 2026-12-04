#pragma once

#include <iostream>
#include <random>
#include <vector>
#include <algorithm>
#include <stdexcept>
#include <string>

// w namespace, bo raylib ma własny typ Color
namespace blackjack {

enum class State {
    playing,
    bust,
    blackjack,
    lost,
    draw,
    win,
    stand
};

enum class Plays {
    stand,
    hit,
    double_down,
    split
};

enum class Color {
    hearts,
    diamonds,
    spades,
    clubs
};

enum class Rank {
    two = 2,
    three,
    four,
    five,
    six,
    seven,
    eight,
    nine,
    ten,
    jack = 11,
    queen,
    king,
    ace
};

class Card {
private:
    Color color;
    Rank rank;

public:
    static const char* colorName(Color value) {
        switch (value) {
        case Color::hearts:   return "hearts";
        case Color::diamonds: return "diamonds";
        case Color::spades:   return "spades";
        case Color::clubs:    return "clubs";
        default:              return "unknown color";
        }
    }

    static const char* rankName(Rank value) {
        switch (value) {
        case Rank::two:   return "two";
        case Rank::three: return "three";
        case Rank::four:  return "four";
        case Rank::five:  return "five";
        case Rank::six:   return "six";
        case Rank::seven: return "seven";
        case Rank::eight: return "eight";
        case Rank::nine:  return "nine";
        case Rank::ten:   return "ten";
        case Rank::jack:  return "jack";
        case Rank::queen: return "queen";
        case Rank::king:  return "king";
        case Rank::ace:   return "ace";
        default:          return "unknown rank";
        }
    }

    Card(Color c, Rank r)
        : color(c), rank(r) {}

    void showCard() const {
        std::cout << rankName(rank) << " of " << colorName(color) << '\n';
    }

    Rank getRank() const {
        return rank;
    }

    Color getColor() const {
        return color;
    }
};

class Deck {
private:
    std::vector<Card> cards;

public:
    Deck() {
        for (int c = 0; c < 4; c++) {
            for (int r = 2; r <= 14; r++) {
                cards.emplace_back(
                    static_cast<Color>(c),
                    static_cast<Rank>(r)
                    );
            }
        }
    }

    void shuffleDeck() {
        std::random_device rd;
        std::mt19937 gen(rd());

        std::shuffle(cards.begin(), cards.end(), gen);
    }

    Card drawCard() {
        if (cards.empty()) {
            throw std::runtime_error("draw card is empty");
        }

        Card card = cards.back();
        cards.pop_back();
        return card;
    }
};

class Player {
private:
    std::vector<int> points;
    std::vector<State> states;
    //std::vector<Card> hand;
    std::vector<std::vector<Card>> hands;

    void addHand() {
        hands.emplace_back();
        points.emplace_back(0);
        states.emplace_back(State::playing);
    }

    static constexpr int maxHands = 4;

    static int checkPoints(const Card& card){
        switch (card.getRank()) {
            case Rank::ace:
                return 11;
            case Rank::two:
                return 2;
            case Rank::three:
                return 3;
            case Rank::four:
                return 4;
            case Rank::five:
                return 5;
            case Rank::six:
                return 6;
            case Rank::seven:
                return 7;
            case Rank::eight:
                return 8;
            case Rank::nine:
                return 9;
            case Rank::ten:
            case Rank::jack:
            case Rank::queen:
            case Rank::king:
                return 10;
        }
        return 0;
    }

    void countPoints(int handNum) {
        int sum = 0;
        int aces = 0;
        for (const Card& card : hands[handNum]) {
            sum += checkPoints(card);
            if (card.getRank() == Rank::ace) {
                aces++;
            }
        }
        while (sum > 21 and aces > 0) {
            sum -= 10;
            aces--;
        }
        points[handNum] = sum;
    }
public:
    Player() {
        addHand();
    }

    bool isPlaying(int handNum = 0) const {
        return states[handNum] == State::playing;
    }

    State getState(int handNum = 0) const {
        return states[handNum];
    }

    void addPoints(const Card& card, int handNum = 0) {
        hands[handNum].emplace_back(card);
        countPoints(handNum);
    }

    bool hasBlackjack(int handNum = 0) const {
        return handsCount() == 1 and hands[handNum].size() == 2 and points[handNum] == 21;
    }

    int getPoints(int handNum = 0) const {
        return points[handNum];
    }

    const std::vector<Card>& getHand(int handNum = 0) const {
        return hands[handNum];
    }

    int handsCount() const {
        return static_cast<int>(hands.size());
    }

    void showHand(int handNum = 0) const {
        for (const Card& card : hands[handNum]) {
            card.showCard();
        }
        std::cout << "Punkty: " << points[handNum] << std::endl;
    }

    void statusChange(const State newState, int handNum = 0) {
        states[handNum] = newState;
    }

    void showHand(std::string name, int handNum = 0) const {
        std::cout << "Karty " << name;
        if (hands.size() > 1) {
            std::cout << " (ręka " << handNum + 1 << ")";
        }
        std::cout << ": " << std::endl;
        for (const Card& card : hands[handNum]) {
            card.showCard();
        }
        std::cout << "Punkty: " << points[handNum] << std::endl;
    }

    // split tylko dla kart o tej samej wartości
    bool canSplit(int handNum) const {
        return handsCount() < maxHands
               and hands[handNum].size() == 2
               and checkPoints(hands[handNum][0]) == checkPoints(hands[handNum][1]);
    }

    bool isPairOfAces(int handNum) const {
        return hands[handNum].size() == 2
               and hands[handNum][0].getRank() == Rank::ace
               and hands[handNum][1].getRank() == Rank::ace;
    }

    bool canDoubleDown(int handNum) const {
        return hands[handNum].size() == 2;
    }

    void split(int handNum) {
        Card card = hands[handNum].back();
        hands[handNum].pop_back();
        countPoints(handNum);

        addHand();
        addPoints(card, handsCount() - 1);
    }
};

} // namespace blackjack
