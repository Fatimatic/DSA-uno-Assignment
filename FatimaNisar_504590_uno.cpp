#include "uno.h"
#include <iostream>
#include <vector>
#include <string>
#include <random>
#include <algorithm>
#include <sstream>

class DerivedUNOGame : public UNOGame {
private:
    std::vector<Card> deck;
    std::vector<Card> discardPile;
    std::vector<std::vector<Card>> players;
    int numPlayers;
    int currentPlayer;
    int direction; // 1 = clockwise, -1 = counterclockwise
    bool gameOver = false;
    int winner = -1;

    // Helper: generate all cards
    void generateDeck() {
        static const std::vector<std::string> colors = {"Red", "Green", "Blue", "Yellow"};
        static const std::vector<std::string> values = {"1","2","3","4","5","6","7","8","9"};
        static const std::vector<std::string> actions = {"Skip","Reverse","Draw Two"};

        deck.clear();

        for (auto &color : colors) {
            deck.push_back({color, "0"});
            for (auto &v : values) {
                deck.push_back({color, v});
                deck.push_back({color, v});
            }
            for (auto &a : actions) {
                deck.push_back({color, a});
                deck.push_back({color, a});
            }
        }
    }

    // Helper: check if a card can be played
    bool canPlay(const Card &card, const Card &top) const {
        return (card.color == top.color || card.value == top.value);
    }

    // Helper: apply action effects
    void applyAction(const std::string &action) {
        if (action == "Skip") {
            currentPlayer = nextPlayer();
        } else if (action == "Reverse") {
            direction *= -1;
            if (numPlayers == 2) currentPlayer = nextPlayer();
        } else if (action == "Draw Two") {
            int next = nextPlayer();
            for (int i = 0; i < 2 && !deck.empty(); ++i) {
                players[next].push_back(deck.back());
                deck.pop_back();
            }
            currentPlayer = nextPlayer();
        }
    }

    // Helper: get next player index
    int nextPlayer() const {
        return (currentPlayer + direction + numPlayers) % numPlayers;
    }

public:
    DerivedUNOGame(int n) : numPlayers(n), currentPlayer(0), direction(1) {
        players.resize(numPlayers);
    }

    void initialize() override {
        generateDeck();

        std::mt19937 rng(1234);
        std::shuffle(deck.begin(), deck.end(), rng);

        for (int i = 0; i < numPlayers; ++i)
            for (int j = 0; j < 7; ++j) {
                players[i].push_back(deck.back());
                deck.pop_back();
            }

        discardPile.push_back(deck.back());
        deck.pop_back();

        gameOver = false;
        winner = -1;
        currentPlayer = 0;
        direction = 1;
    }

    void playTurn() override {
        if (gameOver) return;

        Card top = discardPile.back();
        auto &hand = players[currentPlayer];

        // 1️⃣ Try to find a playable card
        int playIndex = -1;
        for (int i = 0; i < (int)hand.size(); ++i) {
            if (canPlay(hand[i], top)) {
                playIndex = i;
                break;
            }
        }

        // 2️⃣ If no playable card, draw one
        if (playIndex == -1 && !deck.empty()) {
            Card drawn = deck.back();
            deck.pop_back();
            if (canPlay(drawn, top)) {
                discardPile.push_back(drawn);
                applyAction(drawn.value);
            } else {
                hand.push_back(drawn);
            }
        } else if (playIndex != -1) {
            Card played = hand[playIndex];
            discardPile.push_back(played);
            hand.erase(hand.begin() + playIndex);
            applyAction(played.value);
        }

        // 3️⃣ UNO or WIN check
        if (hand.size() == 1)
            std::cout << "Player " << currentPlayer << " says UNO!\n";
        if (hand.empty()) {
            gameOver = true;
            winner = currentPlayer;
        }

        // 4️⃣ Move to next player
        if (!gameOver)
            currentPlayer = nextPlayer();
    }

    bool isGameOver() const override { return gameOver; }
    int getWinner() const override { return winner; }

    std::string getState() const override {
        std::ostringstream out;
        out << "Player " << currentPlayer << "'s turn, Direction: "
            << (direction == 1 ? "Clockwise" : "Counter-clockwise")
            << ", Top: " << discardPile.back().color << " " << discardPile.back().value
            << ", Players cards: ";

        for (int i = 0; i < numPlayers; ++i) {
            out << "P" << i << ":" << players[i].size();
            if (i != numPlayers - 1) out << ", ";
        }
        return out.str();
    }
};

#ifdef TEST_UNO
int main() {
    DerivedUNOGame game(2);
    game.initialize();

    std::cout << game.getState() << std::endl;
    game.playTurn();
    std::cout << game.getState() << std::endl;
    game.playTurn();
    std::cout << game.getState() << std::endl;
    game.playTurn();
    std::cout << game.getState() << std::endl;
}
#endif
