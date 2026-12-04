#include <iostream>
#include <string>

#include "blackjack.h"
#include "gui.h"

using namespace blackjack;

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
    std::string mode;
    while (mode != "1" and mode != "2") {
        std::cout << "Jak chcesz grać? [1] konsola, [2] wersja graficzna: " << std::endl;
        if (!(std::cin >> mode)) {
            return 0;
        }
    }

    if (mode == "2") {
        return runGui();
    }

    Deck deck;
    deck.shuffleDeck();

    StartGame(deck);
    // Card card = deck.drawCard();

    // card.showCard();
}