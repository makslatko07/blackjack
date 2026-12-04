// Wersja graficzna blackjacka (raylib) z systemem zakładów, uruchamiana przez runGui() z main.cpp.
// Zasady gry są te same co w wersji konsolowej (main.cpp), klasy pochodzą z blackjack.h.
#include <algorithm>
#include <map>
#include <string>
#include <vector>

#include "blackjack.h"
#include "gui.h"
#include "raylib.h"

#ifndef ASSETS_DIR
#define ASSETS_DIR "assets"
#endif

using blackjack::Card;
using blackjack::Deck;
using blackjack::Player;
using blackjack::Rank;
using blackjack::State;
using Suit = blackjack::Color;   // Color to w raylib kolor RGBA, więc kolor karty nazywamy Suit

// wszystko poniżej jest widoczne tylko w tym pliku, na zewnątrz jest tylko runGui()
namespace {

constexpr int screenWidth = 1100;
constexpr int screenHeight = 720;
constexpr float cardWidth = 90;
constexpr float cardHeight = 130;
constexpr int startBalance = 1000;
constexpr int chipValues[] = {10, 25, 50, 100};
constexpr float dealerDelay = 0.6f;   // sekundy między kartami krupiera

const Color feltColor = {24, 112, 58, 255};
const Color feltDark = {12, 66, 34, 255};
const Color gold = {240, 196, 64, 255};
const Color cardRed = {200, 30, 40, 255};
const Color cardBlack = {25, 25, 25, 255};

enum class Phase {
    betting,
    playerTurn,
    dealerTurn,
    roundOver
};

struct Game {
    Deck deck;
    Player dealer;
    Player player;
    std::vector<int> bets;      // zakład każdej ręki gracza (rośnie przy split i double down)
    std::vector<int> payouts;   // ile wróciło z każdej ręki po rundzie
    int balance = startBalance; // pieniądze, które nie leżą na stole
    int bet = 0;                // zakład układany przed rozdaniem
    int lastBet = 0;
    int currentHand = 0;
    Phase phase = Phase::betting;
    float dealerTimer = 0;
    std::string message = "Postaw zakład i kliknij Rozdaj";
};

// ---------- czcionka i tekst ----------

Font font;

void loadFont() {
    // domyślna czcionka raylib nie ma polskich znaków, więc ładujemy TTF z wybranymi znakami
    std::string chars;
    for (int c = 32; c < 127; c++) {
        chars += static_cast<char>(c);
    }
    chars += "ąćęłńóśźżĄĆĘŁŃÓŚŹŻ";

    const std::string paths[] = {
        std::string(ASSETS_DIR) + "/font.ttf",
        "/System/Library/Fonts/Supplemental/Arial Bold.ttf",
        "/System/Library/Fonts/Supplemental/Arial.ttf",
        "C:/Windows/Fonts/arialbd.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"
    };
    for (const std::string& path : paths) {
        if (FileExists(path.c_str())) {
            int count = 0;
            int* codepoints = LoadCodepoints(chars.c_str(), &count);
            font = LoadFontEx(path.c_str(), 64, codepoints, count);
            UnloadCodepoints(codepoints);
            SetTextureFilter(font.texture, TEXTURE_FILTER_BILINEAR);
            return;
        }
    }
    font = GetFontDefault();
}

void drawText(const std::string& text, float x, float y, float size, Color color) {
    DrawTextEx(font, text.c_str(), {x, y}, size, 1, color);
}

float textWidth(const std::string& text, float size) {
    return MeasureTextEx(font, text.c_str(), size, 1).x;
}

void drawTextCentered(const std::string& text, float centerX, float y, float size, Color color) {
    drawText(text, centerX - textWidth(text, size) / 2, y, size, color);
}

// ---------- obrazki kart (opcjonalne) ----------

std::map<std::string, Texture2D> textures;

std::string textureName(const Card& card) {
    return std::string(Card::rankName(card.getRank())) + "_of_" + Card::colorName(card.getColor());
}

void loadTexture(const std::string& name) {
    const std::string path = std::string(ASSETS_DIR) + "/cards/" + name + ".png";
    if (FileExists(path.c_str())) {
        Texture2D texture = LoadTexture(path.c_str());
        SetTextureFilter(texture, TEXTURE_FILTER_BILINEAR);
        textures[name] = texture;
    }
}

// jeśli w assets/cards są pliki np. ace_of_hearts.png albo back.png, to są używane zamiast rysowanych kart
void loadTextures() {
    for (int c = 0; c < 4; c++) {
        for (int r = 2; r <= 14; r++) {
            loadTexture(textureName(Card(static_cast<Suit>(c), static_cast<Rank>(r))));
        }
    }
    loadTexture("back");
}

bool drawTexture(const std::string& name, float x, float y) {
    auto it = textures.find(name);
    if (it == textures.end()) {
        return false;
    }
    const Texture2D& texture = it->second;
    DrawTexturePro(texture,
                   {0, 0, static_cast<float>(texture.width), static_cast<float>(texture.height)},
                   {x, y, cardWidth, cardHeight}, {0, 0}, 0, WHITE);
    return true;
}

// ---------- rysowanie kart ----------

void triangle(Vector2 a, Vector2 b, Vector2 c, Color color) {
    // raylib rysuje trójkąt tylko przy jednej kolejności wierzchołków, więc rysujemy obie
    DrawTriangle(a, b, c, color);
    DrawTriangle(a, c, b, color);
}

void drawSuit(Suit suit, float cx, float cy, float s, Color color) {
    switch (suit) {
        case Suit::hearts:
            DrawCircleV({cx - s * 0.24f, cy - s * 0.12f}, s * 0.27f, color);
            DrawCircleV({cx + s * 0.24f, cy - s * 0.12f}, s * 0.27f, color);
            triangle({cx - s * 0.5f, cy - s * 0.02f}, {cx + s * 0.5f, cy - s * 0.02f}, {cx, cy + s * 0.55f}, color);
            break;
        case Suit::diamonds:
            triangle({cx, cy - s * 0.55f}, {cx - s * 0.4f, cy}, {cx + s * 0.4f, cy}, color);
            triangle({cx - s * 0.4f, cy}, {cx + s * 0.4f, cy}, {cx, cy + s * 0.55f}, color);
            break;
        case Suit::spades:
            DrawCircleV({cx - s * 0.24f, cy + s * 0.08f}, s * 0.25f, color);
            DrawCircleV({cx + s * 0.24f, cy + s * 0.08f}, s * 0.25f, color);
            triangle({cx, cy - s * 0.55f}, {cx - s * 0.48f, cy + s * 0.02f}, {cx + s * 0.48f, cy + s * 0.02f}, color);
            triangle({cx, cy + s * 0.1f}, {cx - s * 0.16f, cy + s * 0.55f}, {cx + s * 0.16f, cy + s * 0.55f}, color);
            break;
        case Suit::clubs:
            DrawCircleV({cx, cy - s * 0.26f}, s * 0.22f, color);
            DrawCircleV({cx - s * 0.25f, cy + s * 0.08f}, s * 0.22f, color);
            DrawCircleV({cx + s * 0.25f, cy + s * 0.08f}, s * 0.22f, color);
            DrawCircleV({cx, cy}, s * 0.12f, color);
            triangle({cx, cy}, {cx - s * 0.16f, cy + s * 0.55f}, {cx + s * 0.16f, cy + s * 0.55f}, color);
            break;
    }
}

std::string rankLabel(Rank rank) {
    switch (rank) {
        case Rank::jack:  return "J";
        case Rank::queen: return "Q";
        case Rank::king:  return "K";
        case Rank::ace:   return "A";
        default:          return std::to_string(static_cast<int>(rank));
    }
}

bool isRed(Suit suit) {
    return suit == Suit::hearts || suit == Suit::diamonds;
}

void drawCardShadow(float x, float y) {
    DrawRectangleRounded({x + 3, y + 4, cardWidth, cardHeight}, 0.12f, 8, Fade(BLACK, 0.3f));
}

void drawCard(const Card& card, float x, float y) {
    drawCardShadow(x, y);
    if (drawTexture(textureName(card), x, y)) {
        return;
    }

    const Rectangle rect = {x, y, cardWidth, cardHeight};
    DrawRectangleRounded(rect, 0.12f, 8, RAYWHITE);
    DrawRectangleRoundedLinesEx(rect, 0.12f, 8, 1.5f, LIGHTGRAY);

    const Color color = isRed(card.getColor()) ? cardRed : cardBlack;
    const std::string label = rankLabel(card.getRank());
    drawText(label, x + 8, y + 6, 24, color);
    drawSuit(card.getColor(), x + 8 + textWidth(label, 24) / 2, y + 42, 14, color);
    drawSuit(card.getColor(), x + cardWidth / 2, y + cardHeight / 2 + 8, 42, color);
    drawText(label, x + cardWidth - 8 - textWidth(label, 24), y + cardHeight - 30, 24, color);
}

void drawCardBack(float x, float y) {
    drawCardShadow(x, y);
    if (drawTexture("back", x, y)) {
        return;
    }

    DrawRectangleRounded({x, y, cardWidth, cardHeight}, 0.12f, 8, RAYWHITE);
    const Rectangle inner = {x + 6, y + 6, cardWidth - 12, cardHeight - 12};
    DrawRectangleRounded(inner, 0.1f, 8, {150, 25, 35, 255});
    DrawRectangleRoundedLinesEx({inner.x + 5, inner.y + 5, inner.width - 10, inner.height - 10}, 0.1f, 8, 2, Fade(WHITE, 0.5f));
    drawSuit(Suit::spades, x + cardWidth / 2, y + cardHeight / 2, 34, Fade(WHITE, 0.35f));
}

// karty jednej ręki, lekko na siebie nachodzące, wyśrodkowane na centerX
void drawCards(const std::vector<Card>& cards, float centerX, float y, float spacing, bool holeCard) {
    const int count = static_cast<int>(cards.size()) + (holeCard ? 1 : 0);
    const float width = cardWidth + (count - 1) * spacing;
    float x = centerX - width / 2;
    for (const Card& card : cards) {
        drawCard(card, x, y);
        x += spacing;
    }
    if (holeCard) {
        drawCardBack(x, y);
    }
}

// ---------- żetony i przyciski ----------

Color chipColor(int value) {
    switch (value) {
        case 10:  return {40, 90, 200, 255};
        case 25:  return {130, 50, 170, 255};
        case 50:  return {200, 45, 45, 255};
        default:  return {35, 35, 35, 255};
    }
}

void drawChip(float cx, float cy, int value, float radius, bool enabled) {
    const float alpha = enabled ? 1.0f : 0.35f;
    DrawCircleV({cx + 2, cy + 3}, radius, Fade(BLACK, 0.3f * alpha));
    DrawCircleV({cx, cy}, radius, Fade(chipColor(value), alpha));
    for (int i = 0; i < 8; i++) {
        DrawRing({cx, cy}, radius * 0.82f, radius, i * 45.0f, i * 45.0f + 20.0f, 6, Fade(WHITE, 0.9f * alpha));
    }
    DrawRing({cx, cy}, radius * 0.62f, radius * 0.68f, 0, 360, 36, Fade(WHITE, 0.6f * alpha));
    const float size = radius * 0.62f;
    drawTextCentered(std::to_string(value), cx, cy - size / 2, size, Fade(WHITE, alpha));
}

// stos żetonów odpowiadający kwocie (największe nominały na dole)
void drawChipStack(float cx, float bottomY, int amount, float radius) {
    int drawn = 0;
    for (int i = 3; i >= 0 and drawn < 15; i--) {
        while (amount >= chipValues[i] and drawn < 15) {
            drawChip(cx, bottomY - drawn * 5.0f, chipValues[i], radius, true);
            amount -= chipValues[i];
            drawn++;
        }
    }
}

int biggestChip(int amount) {
    for (int i = 3; i > 0; i--) {
        if (amount >= chipValues[i]) {
            return chipValues[i];
        }
    }
    return chipValues[0];
}

bool chipButton(float cx, float cy, int value, bool enabled) {
    const bool hover = enabled and CheckCollisionPointCircle(GetMousePosition(), {cx, cy}, 34);
    drawChip(cx, hover ? cy - 4 : cy, value, 34, enabled);
    return hover and IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

bool button(Rectangle rect, const std::string& label, bool enabled) {
    const bool hover = enabled and CheckCollisionPointRec(GetMousePosition(), rect);
    const Color fill = !enabled ? Color{60, 60, 60, 200} : hover ? Color{60, 60, 60, 255} : Color{30, 30, 30, 235};
    DrawRectangleRounded(rect, 0.35f, 8, fill);
    DrawRectangleRoundedLinesEx(rect, 0.35f, 8, 2, enabled ? gold : Color{110, 110, 110, 255});
    drawTextCentered(label, rect.x + rect.width / 2, rect.y + rect.height / 2 - 11, 22, enabled ? WHITE : GRAY);
    return hover and IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

// ---------- logika rundy ----------

void nextHand(Game& game) {
    // przechodzi do następnej ręki, która jeszcze gra, albo do tury krupiera
    while (game.currentHand < game.player.handsCount() and !game.player.isPlaying(game.currentHand)) {
        game.currentHand++;
    }
    if (game.currentHand >= game.player.handsCount()) {
        game.phase = Phase::dealerTurn;
        game.dealerTimer = 0;
        game.message = "Krupier dobiera...";
    }
}

void checkHand(Game& game, int handNum) {
    // tak samo jak w wersji konsolowej: powyżej 21 bust, równo 21 kończy rękę
    if (game.player.getPoints(handNum) > 21) {
        game.player.statusChange(State::bust, handNum);
    }
    else if (game.player.getPoints(handNum) == 21 and game.player.isPlaying(handNum)) {
        game.player.statusChange(State::stand, handNum);
    }
}

void startRound(Game& game) {
    game.deck = Deck();
    game.deck.shuffleDeck();
    game.dealer = Player();
    game.player = Player();
    game.bets = {game.bet};
    game.payouts.clear();
    game.lastBet = game.bet;
    game.bet = 0;
    game.currentHand = 0;
    game.phase = Phase::playerTurn;
    game.message = "Twój ruch";

    game.dealer.addPoints(game.deck.drawCard());
    for (int c = 0; c < 2; c++) {
        game.player.addPoints(game.deck.drawCard());
    }

    if (game.player.hasBlackjack()) {
        game.player.statusChange(State::blackjack);
    }
    nextHand(game);
}

bool canDoubleDown(const Game& game) {
    return game.player.canDoubleDown(game.currentHand) and game.balance >= game.bets[game.currentHand];
}

bool canSplit(const Game& game) {
    return game.player.canSplit(game.currentHand) and game.balance >= game.bets[game.currentHand];
}

void hit(Game& game) {
    game.player.addPoints(game.deck.drawCard(), game.currentHand);
    checkHand(game, game.currentHand);
    nextHand(game);
}

void stand(Game& game) {
    game.player.statusChange(State::stand, game.currentHand);
    nextHand(game);
}

void doubleDown(Game& game) {
    const int handNum = game.currentHand;
    game.balance -= game.bets[handNum];
    game.bets[handNum] *= 2;
    game.player.addPoints(game.deck.drawCard(), handNum);
    game.player.statusChange(State::stand, handNum);
    checkHand(game, handNum);
    nextHand(game);
}

void split(Game& game) {
    const int handNum = game.currentHand;
    const int handBet = game.bets[handNum];
    const bool splitAces = game.player.isPairOfAces(handNum);

    game.balance -= handBet;
    game.player.split(handNum);
    game.bets.push_back(handBet);

    const int newHand = game.player.handsCount() - 1;
    game.player.addPoints(game.deck.drawCard(), handNum);
    game.player.addPoints(game.deck.drawCard(), newHand);

    if (splitAces) {
        // po splicie asów każda ręka dostaje tylko jedną kartę
        game.player.statusChange(State::stand, handNum);
        game.player.statusChange(State::stand, newHand);
    }
    checkHand(game, handNum);
    checkHand(game, newHand);
    nextHand(game);
}

// ten sam wynik co CheckResult w wersji konsolowej, tylko bez wypisywania
State handResult(const Player& player, const Player& dealer, int handNum) {
    const int playerPoints = player.getPoints(handNum);
    const int dealerPoints = dealer.getPoints();

    if (player.getState(handNum) == State::bust) {
        return State::bust;
    }
    if (player.getState(handNum) == State::blackjack) {
        return dealer.hasBlackjack() ? State::draw : State::blackjack;
    }
    if (dealer.hasBlackjack()) {
        return State::lost;
    }
    if (dealerPoints > 21 || playerPoints > dealerPoints) {
        return State::win;
    }
    if (playerPoints < dealerPoints) {
        return State::lost;
    }
    return State::draw;
}

int payout(State result, int bet) {
    switch (result) {
        case State::blackjack: return bet + bet * 3 / 2;   // blackjack płaci 3:2
        case State::win:       return bet * 2;
        case State::draw:      return bet;                 // zwrot zakładu
        default:               return 0;
    }
}

void settleRound(Game& game) {
    int returned = 0;
    int staked = 0;
    for (int handNum = 0; handNum < game.player.handsCount(); handNum++) {
        const State result = handResult(game.player, game.dealer, handNum);
        game.player.statusChange(result, handNum);
        game.payouts.push_back(payout(result, game.bets[handNum]));
        returned += game.payouts.back();
        staked += game.bets[handNum];
    }
    game.balance += returned;

    const int net = returned - staked;
    if (net > 0) {
        game.message = "Wygrałeś " + std::to_string(net) + "!";
    }
    else if (net < 0) {
        game.message = "Przegrałeś " + std::to_string(-net);
    }
    else {
        game.message = "Wychodzisz na zero";
    }
    game.phase = Phase::roundOver;
}

void updateDealer(Game& game, float deltaTime) {
    game.dealerTimer += deltaTime;
    if (game.dealerTimer < dealerDelay) {
        return;
    }
    game.dealerTimer = 0;

    // krupier dobiera do 17, tylko jeśli jakaś ręka gracza nie ma bust
    bool anyHandAlive = false;
    for (int handNum = 0; handNum < game.player.handsCount(); handNum++) {
        if (game.player.getState(handNum) != State::bust) {
            anyHandAlive = true;
        }
    }
    if (anyHandAlive and game.dealer.getPoints() < 17) {
        game.dealer.addPoints(game.deck.drawCard());
        return;
    }
    settleRound(game);
}

void nextRound(Game& game) {
    game.phase = Phase::betting;
    // ten sam zakład co poprzednio, o ile starczy pieniędzy
    game.bet = std::min(game.lastBet, game.balance);
    game.balance -= game.bet;
    game.message = "Postaw zakład i kliknij Rozdaj";
}

bool isBankrupt(const Game& game) {
    return game.balance + game.bet < chipValues[0];
}

// ---------- rysowanie stołu ----------

void drawTable(const Game& game) {
    ClearBackground(feltDark);
    DrawCircleGradient(screenWidth / 2, screenHeight / 2 - 60, 760, feltColor, feltDark);

    drawTextCentered("BLACKJACK PŁACI 3 DO 2", screenWidth / 2.0f, 282, 24, Fade(gold, 0.55f));
    drawTextCentered("Krupier dobiera do 17", screenWidth / 2.0f, 312, 18, Fade(WHITE, 0.35f));

    int onTable = 0;
    if (game.phase == Phase::betting) {
        onTable = game.bet;
    }
    else if (game.phase != Phase::roundOver) {
        for (int handBet : game.bets) {
            onTable += handBet;
        }
    }
    DrawRectangle(0, 0, screenWidth, 48, Fade(BLACK, 0.35f));
    drawText("Saldo: " + std::to_string(game.balance), 20, 12, 26, gold);
    const std::string table = "Na stole: " + std::to_string(onTable);
    drawText(table, screenWidth - 20 - textWidth(table, 26), 12, 26, WHITE);
}

void drawDealer(const Game& game) {
    if (game.phase == Phase::betting) {
        return;
    }
    const std::string label = "Krupier: " + std::to_string(game.dealer.getPoints());
    drawTextCentered(label, screenWidth / 2.0f, 64, 24, WHITE);
    // zakryta karta tylko dla wyglądu - krupier dobiera drugą kartę dopiero po ruchach gracza
    drawCards(game.dealer.getHand(), screenWidth / 2.0f, 100, 50, game.phase == Phase::playerTurn);
}

std::string resultLabel(State result, int bet, int paid) {
    switch (result) {
        case State::blackjack: return "BLACKJACK +" + std::to_string(paid - bet);
        case State::win:       return "WYGRANA +" + std::to_string(paid - bet);
        case State::draw:      return "REMIS";
        case State::bust:      return "BUST";
        default:               return "PRZEGRANA";
    }
}

Color resultColor(State result) {
    switch (result) {
        case State::blackjack:
        case State::win:  return {30, 150, 70, 255};
        case State::draw: return {90, 90, 90, 255};
        default:          return {170, 35, 35, 255};
    }
}

void drawPlayerHands(const Game& game) {
    const int count = game.player.handsCount();
    const float regionWidth = static_cast<float>(screenWidth) / count;
    const float spacing = count > 2 ? 26 : 38;
    const float y = 370;

    for (int handNum = 0; handNum < count; handNum++) {
        const float centerX = regionWidth * (handNum + 0.5f);
        const std::vector<Card>& cards = game.player.getHand(handNum);

        if (game.phase == Phase::playerTurn and handNum == game.currentHand) {
            const float width = cardWidth + (cards.size() - 1) * spacing;
            DrawRectangleRoundedLinesEx({centerX - width / 2 - 10, y - 10, width + 20, cardHeight + 20}, 0.1f, 8, 3, gold);
        }
        drawCards(cards, centerX, y, spacing, false);

        std::string info = std::to_string(game.player.getPoints(handNum)) + " pkt";
        if (count > 1) {
            info = "Ręka " + std::to_string(handNum + 1) + ": " + info;
        }
        drawTextCentered(info, centerX, y + cardHeight + 16, 22, WHITE);
        drawChip(centerX - 40, y + cardHeight + 60, biggestChip(game.bets[handNum]), 14, true);
        drawText(std::to_string(game.bets[handNum]), centerX - 18, y + cardHeight + 49, 22, gold);

        if (game.phase == Phase::roundOver) {
            const State result = game.player.getState(handNum);
            const std::string label = resultLabel(result, game.bets[handNum], game.payouts[handNum]);
            const float width = textWidth(label, 22) + 24;
            const Rectangle badge = {centerX - width / 2, y + cardHeight / 2 - 18, width, 36};
            DrawRectangleRounded(badge, 0.4f, 8, resultColor(result));
            DrawRectangleRoundedLinesEx(badge, 0.4f, 8, 2, WHITE);
            drawTextCentered(label, centerX, badge.y + 7, 22, WHITE);
        }
    }
}

// ---------- panele z przyciskami ----------

void bettingPanel(Game& game) {
    drawTextCentered("Twój zakład", screenWidth / 2.0f, 390, 24, Fade(WHITE, 0.7f));
    if (game.bet > 0) {
        drawChipStack(screenWidth / 2.0f, 470, game.bet, 30);
    }
    drawTextCentered(std::to_string(game.bet), screenWidth / 2.0f, 510, 40, gold);

    float x = 290;
    for (int value : chipValues) {
        if (chipButton(x, 645, value, game.balance >= value)) {
            game.balance -= value;
            game.bet += value;
        }
        x += 90;
    }

    if (button({660, 620, 150, 50}, "Wyczyść", game.bet > 0) or (IsKeyPressed(KEY_BACKSPACE) and game.bet > 0)) {
        game.balance += game.bet;
        game.bet = 0;
    }
    if (button({830, 620, 170, 50}, "Rozdaj [Enter]", game.bet > 0) or (IsKeyPressed(KEY_ENTER) and game.bet > 0)) {
        startRound(game);
    }
}

void playerPanel(Game& game) {
    // najpierw rysujemy wszystkie przyciski, dopiero potem wykonujemy ruch
    const float y = 630;
    const bool doubleAllowed = canDoubleDown(game);
    const bool splitAllowed = canSplit(game);
    const bool hitClicked = button({190, y, 160, 50}, "Hit [H]", true) or IsKeyPressed(KEY_H);
    const bool standClicked = button({370, y, 160, 50}, "Stand [S]", true) or IsKeyPressed(KEY_S);
    const bool doubleClicked = button({550, y, 160, 50}, "Double [D]", doubleAllowed) or (IsKeyPressed(KEY_D) and doubleAllowed);
    const bool splitClicked = button({730, y, 160, 50}, "Split [P]", splitAllowed) or (IsKeyPressed(KEY_P) and splitAllowed);

    if (hitClicked) {
        hit(game);
    }
    else if (standClicked) {
        stand(game);
    }
    else if (doubleClicked) {
        doubleDown(game);
    }
    else if (splitClicked) {
        split(game);
    }
}

void roundOverPanel(Game& game) {
    if (isBankrupt(game)) {
        drawTextCentered("Bankrut!", screenWidth / 2.0f, 590, 26, gold);
        if (button({screenWidth / 2.0f - 140, 630, 280, 50}, "Nowa gra [Enter]", true) or IsKeyPressed(KEY_ENTER)) {
            game = Game();
        }
    }
    else if (button({screenWidth / 2.0f - 140, 630, 280, 50}, "Następna runda [Enter]", true) or IsKeyPressed(KEY_ENTER)) {
        nextRound(game);
    }
}

} // namespace

int runGui() {
    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_WINDOW_HIGHDPI);
    InitWindow(screenWidth, screenHeight, "Blackjack");
    SetTargetFPS(60);
    loadFont();
    loadTextures();

    Game game;

    while (!WindowShouldClose()) {
        if (game.phase == Phase::dealerTurn) {
            updateDealer(game, GetFrameTime());
        }

        BeginDrawing();
        drawTable(game);
        drawDealer(game);

        switch (game.phase) {
            case Phase::betting:
                bettingPanel(game);
                break;
            case Phase::playerTurn:
                drawPlayerHands(game);
                playerPanel(game);
                break;
            case Phase::dealerTurn:
                drawPlayerHands(game);
                break;
            case Phase::roundOver:
                drawPlayerHands(game);
                roundOverPanel(game);
                break;
        }

        if (game.phase != Phase::betting) {
            drawTextCentered(game.message, screenWidth / 2.0f, 575, 26, WHITE);
        }
        else {
            drawTextCentered(game.message, screenWidth / 2.0f, 575, 22, Fade(WHITE, 0.6f));
        }
        EndDrawing();
    }

    for (auto& [name, texture] : textures) {
        UnloadTexture(texture);
    }
    if (font.texture.id != GetFontDefault().texture.id) {
        UnloadFont(font);
    }
    CloseWindow();
    return 0;
}
