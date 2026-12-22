#include "Cards.h"
#include "Orders.h"
#include "Player.h"
#include <iostream>
#include <algorithm>

using std::string;
using std::vector;
using std::ostream;
using std::cout;
using std::endl;
using std::find;
using std::rand;

namespace Warzone {

// Define the 5 explicit global string card variants allowed in Warzone
const string cardTypes[5] = {"bomb", "reinforcement", "blockade", "airlift", "diplomacy"};

// =========================================================================
// CARD CLASS IMPLEMENTATION
// =========================================================================

// Parameterized constructor initializing the heap-allocated string pointer
Card::Card(string type) {
    cardType = new string(type);
}

// Copy constructor implementing deep copy of the string data pointer
Card::Card(const Card &other) {
    if (other.cardType != nullptr) {
        this->cardType = new string(*(other.cardType));
    } else {
        this->cardType = nullptr;
    }
}

// Overloaded assignment operator providing safe deep copy and leak prevention
Card& Card::operator=(const Card &other) {
    if (this != &other) {
        delete this->cardType; // Clean up current heap resource
        if (other.cardType != nullptr) {
            this->cardType = new string(*(other.cardType)); // Deep copy string
        } else {
            this->cardType = nullptr;
        }
    }
    return *this;
}

// Destructor releasing the allocated string pointer to ensure zero leaks
Card::~Card() {
    delete cardType;
    cardType = nullptr; // Nullify address to clean up dangling references
}

// Safe getter function to retrieve the raw string value of the card type
string Card::getType() {
    if (cardType != nullptr) {
        return *cardType;
    }
    return "unknown";
}

// Plays a card by adding an order placeholder, removing from hand, and returning to deck
void Card::play(Player* player,Deck* deck,Territory* source,Territory* target,int armyCount,Player* otherPlayer) {
    
    // Check if the required pointers exist.
    if (player == nullptr || deck == nullptr ||player->getHand() == nullptr || player->getOrdersList() == nullptr) {
        std::cout << "Cannot play card: invalid player or deck."
                  << std::endl;
        return;
    }

    Hand* hand = player->getHand();

    // Confirm the player actually holds this card.
    bool cardFound = false;

    for (int i = 0; i < hand->size(); i++) {
        if (hand->getCard(i) == this) {
            cardFound = true;
            break;
        }
    }

    if (!cardFound) {
        std::cout << "Card is not in player's hand."
                  << std::endl;
        return;
    }

    const std::string type = getType();

    std::cout << "Playing card type: " << type << std::endl;

    // Reinforcement cards give 5 additional armies.
    if (type == "reinforcement") {
        player->addReinforcements(5);

        hand->removeCard(this);
        deck->addBackToDeck(this);

        std::cout << "5 reinforcement armies added."
                  << std::endl;
        return;
    }

    // Create the corresponding Order object.
    Order* order = nullptr;

    if (type == "bomb") {
        if (target == nullptr) {
            std::cout << "Bomb requires a target territory."
                      << std::endl;
            return;
        }

        order = new Bomb();
    }
    else if (type == "blockade") {
        if (target == nullptr) {
            std::cout << "Blockade requires a target territory."
                      << std::endl;
            return;
        }

        order = new Blockade();
    }
    else if (type == "airlift") {
        if (source == nullptr || target == nullptr ||
            armyCount <= 0) {
            std::cout << "Airlift requires source, target and armies."
                      << std::endl;
            return;
        }

        order = new Airlift();
    }
    else if (type == "diplomacy") {
        if (otherPlayer == nullptr) {
            std::cout << "Diplomacy requires another player."
                      << std::endl;
            return;
        }

        order = new Negotiate();
    }
    else {
        std::cout << "Unknown card type." << std::endl;
        return;
    }

    // Give the Order all information necessary for execution.
    order->setContext(
        player,
        source,
        target,
        armyCount,
        otherPlayer
    );

    // Use the Player's existing method to issue the order.
    player->issueOrder(order);

    // Transfer the played card from Hand back to Deck.
    hand->removeCard(this);
    deck->addBackToDeck(this);

    std::cout << "Order added to player's OrdersList."
              << std::endl;
}



// Stream insertion operator allowing direct printing of a Card object
ostream& operator<<(ostream &out, Card &card) {
    out << "[Card type: " << card.getType() << "]";
    return out;
}


// =========================================================================
// DECK CLASS IMPLEMENTATION
// =========================================================================

// Constructor instantiating a heap-allocated vector filled evenly with cards
Deck::Deck(int size) {
    cards = new vector<Card*>();
    for (int i = 0; i < size; i++) {
        cards->push_back(new Card(cardTypes[i % 5])); // Cycle through types evenly
    }
}

// Copy constructor cloning all individual inner card pointers deeply
Deck::Deck(const Deck &other) {
    this->cards = new vector<Card*>();
    if (other.cards != nullptr) {
        for (Card *card : *(other.cards)) {
            if (card != nullptr) {
                this->cards->push_back(new Card(*card)); // Clone individual cards
            }
        }
    }
}

// Overloaded assignment operator for safe deck deep duplication assignments
Deck& Deck::operator=(const Deck &other) {
    if (this != &other) {
        // Deep clean internal cards pool safely without destroying the base vector container pointer
        if (this->cards != nullptr) {
            for (Card *card : *cards) {
                delete card; // Deallocate individual cards to clear memory
            }
            this->cards->clear();
        } else {
            this->cards = new vector<Card*>();
        }

        if (other.cards != nullptr) {
            for (Card *card : *(other.cards)) {
                if (card != nullptr) {
                    this->cards->push_back(new Card(*card)); // Deep duplicate
                }
            }
        }
    }
    return *this;
}

// Destructor cleaning up vector structure and its suballocated items fully
Deck::~Deck() {
    if (cards != nullptr) {
        for (Card *card : *cards) {
            delete card; // Free item pointer instances from memory heap
        }
        cards->clear();
        delete cards;   // Clear structural vector allocation
        cards = nullptr;
    }
}

// Fulfills random draw requirement by extracting a single random index card directly
Card *Deck::draw(Hand *hand) {
    if (cards == nullptr || cards->empty() || hand == nullptr) {
        cout << "Deck is out of cards or hand is invalid!" << endl;
        return nullptr;
    }

    int randomIndex = rand() % cards->size(); // Grab a random structural offset index
    Card *cardToDrawPtr = (*cards)[randomIndex]; // Isolate target card item address

    cards->erase(cards->begin() + randomIndex);
    hand->addCard(cardToDrawPtr);

    return cardToDrawPtr;
}

// Utility wrapper allowing played cards to enter back into the deck storage pile
void Deck::addBackToDeck(Card *card) {
    if (card != nullptr && cards != nullptr) {
        cards->push_back(card);
    }
}

// Stream insertion operator displaying remaining deck size and inner content types
ostream& operator<<(ostream &out, const Deck &deck) {
    out << "Deck consists of:\n";
    if (deck.cards != nullptr) {
        for (Card *card : *(deck.cards)) {
            if (card != nullptr) {
                out << " - " << card->getType() << "\n";
            }
        }
    }
    return out;
}


// =========================================================================
// HAND CLASS IMPLEMENTATION
// =========================================================================

// Constructor setting up an empty heap-allocated vector container for the hand
Hand::Hand() {
    cards = new vector<Card*>();
}

// Copy constructor deeply multiplying held card objects into new memory spaces
Hand::Hand(const Hand &other) {
    this->cards = new vector<Card*>();
    if (other.cards != nullptr) {
        for (Card *card : *(other.cards)) {
            if (card != nullptr) {
                this->cards->push_back(new Card(*card)); // Deep replicate elements
            }
        }
    }
}

// Overloaded assignment operator providing memory wiping and new deep copies
Hand& Hand::operator=(const Hand &other) {
    if (this != &other) {
        if (this->cards != nullptr) {
            for (Card *card : *cards) {
                delete card;
            }
            this->cards->clear();
        } else {
            this->cards = new vector<Card*>();
        }

        if (other.cards != nullptr) {
            for (Card *card : *(other.cards)) {
                if (card != nullptr) {
                    this->cards->push_back(new Card(*card));
                }
            }
        }
    }
    return *this;
}

// Destructor ensuring player hand wipes unplayed elements without leaving memory leaks
Hand::~Hand() {
    if (cards != nullptr) {
        for (Card *card : *cards) {
            delete card; // Deallocate inner objects
        }
        cards->clear();
        delete cards; // Free container pointer structure
        cards = nullptr;
    }
}

// Appends a valid drawn card reference straight to the internal vector array
void Hand::addCard(Card *card) {
    if (card != nullptr && cards != nullptr) {
        cards->push_back(card);
    }
}

// Locates matching item pointer entries and deletes the tracking references smoothly
void Hand::removeCard(Card *card) {
    if (cards == nullptr || card == nullptr) return;
    auto it = find(cards->begin(), cards->end(), card); // Search tracking reference match
    if (it != cards->end()) {
        cards->erase(it); // Erase vector element listing entry without deleting target object
    }
}

// Accesses a raw card reference matching an array coordinate index value safely
Card *Hand::getCard(int index) {
    if (cards != nullptr && index >= 0 && index < static_cast<int>(cards->size())) {
        return (*cards)[index];
    }
    return nullptr;
}

// Evaluates the size metric quantifying currently held card elements
int Hand::size() {
    if (cards != nullptr) {
        return static_cast<int>(cards->size());
    }
    return 0;
}

// Stream insertion operator summarizing items currently held inside the player's hand
ostream& operator<<(ostream &out, const Hand &hand) {
    out << "Hand consists of:\n";
    if (hand.cards != nullptr) {
        for (Card *card : *(hand.cards)) {
            if (card != nullptr) {
                out << " - " << card->getType() << "\n";
            }
        }
    }
    return out;
}

}