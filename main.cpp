#include <iostream>
#include <random>
#include <vector>

enum State {
    playing,
    bust,
    blackjack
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
    Card(Color c, Rank r)
        : color(c), rank(r) {}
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

class player {
    public:

};

int main(){

}