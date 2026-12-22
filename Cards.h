#ifndef CARDS_H
#define CARDS_H

#include <iostream>
#include <string>
#include <vector>

namespace Warzone {
	// Forward declarations to avoid compilation loop bugs
class Deck;
class Hand;
class OrdersList;
class Territory;
class Player;

// The 5 card types required: bomb, reinforcement, blockade, airlift, diplomacy
extern const std::string cardTypes[5];

class Card {
	private:
    	std::string *cardType;

	public:
    	Card(std::string type);
        // Copy constructor for deep copying the string pointer
    	Card(const Card& other);
        // Assignment operator for deep copying the string pointer
    	Card& operator=(const Card& other);
    	~Card();

    	std::string getType();
        // Creates the order, drops card from hand, returns it to deck
    	//void play(Player *player, Deck *deck);
		
		void play(Player* player, Deck* deck, Territory* source = nullptr,
			Territory* target = nullptr, int armyCount =0, Player* otherPlayer = nullptr);

    	friend std::ostream& operator<<(std::ostream& out, Card& card);
};

class Deck {
	private:
    	std::vector<Card*> *cards;

	public:
    	Deck(int size);
        // Copy constructor to deeply clone the deck vector
    	Deck(const Deck &other);
        // Assignment operator to deeply clone the deck vector
    	Deck& operator=(const Deck &other);
    	~Deck();

        // Pulls a random card pointer out and puts it in the hand
    	Card *draw(Hand *hand);
        // Puts a card back into the deck pile when it gets played
    	void addBackToDeck(Card *card);

    	friend std::ostream& operator<<(std::ostream &out, const Deck &deck);
};

class Hand {
	private:
    	std::vector<Card*> *cards;

	public:
    	Hand();
        // Copy constructor to deeply clone the hand vector
    	Hand(const Hand &other);
        // Assignment operator to deeply clone the hand vector
    	Hand& operator=(const Hand &other);
    	~Hand();

        // Inserts a card pointer into the hand vector
    	void addCard(Card *card);
        // Removes a card pointer from the hand without deleting it
    	void removeCard(Card *card);

        // Lets the driver grab a card by its array index
    	Card *getCard(int index);
        // Returns total cards currently held so the driver can loop
    	int size();

    	friend std::ostream& operator<<(std::ostream &out, const Hand &hand);
};
}
#endif
