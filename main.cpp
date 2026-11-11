#include <iostream>
#include <random>
#include <vector>
#include <algorithm>
#include <stdexcept>

enum class State {
    playing,
    bust,
    blackjack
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

public:
    Card(Color c, Rank r)
        : color(c), rank(r) {}

    void showCard() const {
        std::cout << rankName(rank) << " of " << colorName(color) << '\n';
    }

    Rank getRank() const {
        return rank;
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
    int points;
    State state;
    std::vector<Card> hand;
    // std::vector<std::vector<Card>> hands;

    int checkPoints(const Card& card){
        switch (card.getRank()) {
            case Rank::ace:
                if (points + 11 > 21) {
                    return 1;
                }else {
                    return 11;
                }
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
    }
public:
    Player() {
        points = 0;
        state = State::playing;
    }

    void addPoints(const Card& card) {
        points += checkPoints(card);
        hand.emplace_back(card);
        // hands[0].emplace_back(card);
    }

    void showHand() const {
        for (const Card& card : hand) {
            card.showCard();
        }
    }
    void showHand(std::string name) const {
        std::cout << "Karty " << name << ": "  << std::endl;
        for (const Card& card : hand) {
            card.showCard();
        }
    }
    // void addHand(std::vector<Card>& hand) {
    //     hands.emplace_back(hand);
    // }
};

void StartGame(Deck& deck){
    Player dealer;
    Player player;

    dealer.addPoints(deck.drawCard());

    for (int c = 0; c < 2; c++) {
        player.addPoints(deck.drawCard());
    }

    dealer.showHand("dealera");
    player.showHand("gracza");
}

int main(){
    Deck deck;
    deck.shuffleDeck();

    StartGame(deck);
    // Card card = deck.drawCard();

    // card.showCard();
}