#include <iostream>
#include <random>
#include <vector>
#include <algorithm>
#include <stdexcept>
#include <string>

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

    // as liczy się tu jako 11, countPoints() zamienia go na 1 gdy ręka przekracza 21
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

    // blackjack to tylko 21 z dwóch pierwszych kart, nie po splicie
    bool hasBlackjack(int handNum = 0) const {
        return handsCount() == 1 and hands[handNum].size() == 2 and points[handNum] == 21;
    }

    int getPoints(int handNum = 0) const {
        return points[handNum];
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

    // można splitować dwie karty o tej samej wartości, np. króla i waleta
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

void CheckResult(Player& player, Player& dealer, int handNum) {
    const int playerPoints = player.getPoints(handNum);
    const int dealerPoints = dealer.getPoints();

    if (player.getState(handNum) == State::bust) {
        std::cout << "przegrałeś mając " << playerPoints << " punktów" << std::endl;
    }
    else if (player.getState(handNum) == State::blackjack) {
        if (dealer.hasBlackjack()) {
            std::cout << "remis, krupier też ma blackjack" << std::endl;
            player.statusChange(State::draw, handNum);
        }
        else {
            std::cout << "Wygrałeś, masz blackjack" << std::endl;
        }
    }
    else if (dealer.hasBlackjack()) {
        std::cout << "Przegrałeś, krupier ma blackjack" << std::endl;
        player.statusChange(State::lost, handNum);
    }
    else if (dealerPoints > 21) {
        std::cout << "wygrałeś, krupier ma bust" << std::endl;
        player.statusChange(State::win, handNum);
    }
    else if (playerPoints > dealerPoints) {
        std::cout << "Wygrałeś" << std::endl;
        player.statusChange(State::win, handNum);
    }
    else if (playerPoints < dealerPoints) {
        std::cout << "Przegrałeś" << std::endl;
        player.statusChange(State::lost, handNum);
    }
    else {
        std::cout << "remis" << std::endl;
        player.statusChange(State::draw, handNum);
    }
}

Plays readPlay() {
    std::string play;
    while (true) {
        std::cout << "Wybierz co chcesz zrobić do wyboru: hit, stand, split, double down [h/s/sp/dd]: " << std::endl;
        if (!(std::cin >> play)) {
            // koniec wejścia (np. Ctrl+D) - stand, żeby gra się nie zapętliła
            return Plays::stand;
        }
        if (play == "hit" || play == "h") {
            return Plays::hit;
        }
        if (play == "stand" || play == "s") {
            return Plays::stand;
        }
        if (play == "split" || play == "sp") {
            return Plays::split;
        }
        if (play == "double" || play == "dd") {
            return Plays::double_down;
        }
        std::cout << "Nieznany ruch: " << play << std::endl;
    }
}

void StartGame(Deck& deck){
    Player dealer;
    Player player;

    dealer.addPoints(deck.drawCard());

    for (int c = 0; c < 2; c++) {
        player.addPoints(deck.drawCard());
    }

    dealer.showHand("krupier");
    player.showHand("gracza");

    if (player.hasBlackjack()) {
        std::cout << "Masz blackjack!" << std::endl;
        player.statusChange(State::blackjack);
    }

    // handsCount() może urosnąć w trakcie pętli po splicie, więc nowe ręce też zostaną zagrane
    for (int handNum = 0; handNum < player.handsCount(); handNum++) {
        if (player.handsCount() > 1) {
            player.showHand("gracza", handNum);
        }

        while (player.isPlaying(handNum)) {
            switch (readPlay()) {
                case Plays::hit:
                    player.addPoints(deck.drawCard(), handNum);
                    player.showHand(handNum);
                    break;
                case Plays::stand:
                    player.statusChange(State::stand, handNum);
                    break;
                case Plays::double_down:
                    if (player.canDoubleDown(handNum)) {
                        player.addPoints(deck.drawCard(), handNum);
                        player.showHand(handNum);
                        player.statusChange(State::stand, handNum);
                    }
                    else {
                        std::cout << "Double down możesz zrobić tylko na dwóch kartach" << std::endl;
                    }
                    break;
                case Plays::split:
                    if (player.canSplit(handNum)) {
                        const bool splitAces = player.isPairOfAces(handNum);
                        player.split(handNum);
                        player.addPoints(deck.drawCard(), handNum);
                        player.addPoints(deck.drawCard(), player.handsCount() - 1);
                        player.showHand("gracza", handNum);

                        if (splitAces) {
                            std::cout << "Po splicie asów każda ręka dostaje tylko jedną kartę" << std::endl;
                            player.statusChange(State::stand, handNum);
                            player.statusChange(State::stand, player.handsCount() - 1);
                        }
                    }
                    else {
                        std::cout << "Nie możesz zrobić split, potrzebujesz dwóch kart o tej samej wartości (max 4 ręce)" << std::endl;
                    }
                    break;
            }
            if (player.getPoints(handNum) > 21) {
                std::cout << "przegrałeś bust" << std::endl;
                player.statusChange(State::bust, handNum);
            }
            else if (player.getPoints(handNum) == 21 and player.isPlaying(handNum)) {
                std::cout << "masz 21" << std::endl;
                player.statusChange(State::stand, handNum);
            }
        }
    }

    // krupier dobiera raz, dopiero po zagraniu wszystkich rąk, i tylko jeśli jakaś ręka nie ma bust
    bool dealerPlays = false;
    for (int handNum = 0; handNum < player.handsCount(); handNum++) {
        if (player.getState(handNum) != State::bust) {
            dealerPlays = true;
        }
    }

    if (dealerPlays) {
        while (dealer.getPoints() < 17) {
            dealer.addPoints(deck.drawCard());
        }
    }

    dealer.showHand("krupier");
    for (int handNum = 0; handNum < player.handsCount(); handNum++) {
        player.showHand("gracz", handNum);
        CheckResult(player, dealer, handNum);
    }
}

int main(){
    Deck deck;
    deck.shuffleDeck();

    StartGame(deck);
    // Card card = deck.drawCard();

    // card.showCard();
}