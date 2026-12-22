// HEADER Guard for PLayerStrategies

#ifndef PLAYERSTRATEGIES_H
#define PLAYERSTRATEGIES_H

#include <vector>
#include <iostream>


namespace Warzone {


class Player;
class Territory;

// The Abstract Strategy: Decisions are made here, not in Player
// All strategies use the same Player, Territory, Order and Map Objects


class PlayerStrategy {


public:
    PlayerStrategy(); //Default constructor
    PlayerStrategy(const PlayerStrategy& other); // Copy Constructor
    PlayerStrategy& operator=(const PlayerStrategy& other); // Copy Assignment operator=
    virtual ~PlayerStrategy(); // Destructor


    // True if an order was added or a Reinforcement card was played; false when finished
    // Pure virtual functions → Makes the class abstract
    virtual bool issueOrder(Player* player) = 0;
    virtual std::vector<Territory*> toAttack(Player* player) = 0;
    virtual std::vector<Territory*> toDefend(Player* player) = 0;

        // Enables Player's deep-copy constructor and assignment operator.
    virtual PlayerStrategy* clone() const = 0;
    virtual const char* getName() const = 0;
    virtual void resetForTurn();
};

// Prints the actual concrete strategy name through virtual dispatch.
// Overloads the operator<<
std::ostream& operator<<(std::ostream& out, const PlayerStrategy& strategy);

// Defining all of the Child classes required with base class Player Strategy

// Joshua's. 
// Human PlayerStrategy Implementation: asks the user to select real game orders.
class HumanPlayerStrategy : public PlayerStrategy {
public:
    HumanPlayerStrategy();
    HumanPlayerStrategy(const HumanPlayerStrategy& other);
    HumanPlayerStrategy& operator=(const HumanPlayerStrategy& other);
    ~HumanPlayerStrategy() override;

    bool issueOrder(Player* player) override;
    std::vector<Territory*> toAttack(Player* player) override;
    std::vector<Territory*> toDefend(Player* player) override;
    PlayerStrategy* clone() const override;
    const char* getName() const override;
};

// Elsana's
class AggressivePlayerStrategy : public PlayerStrategy {
    friend class GameEngine;
private:
    // Grading sheet 1.2.7: no user-defined class objects as members, only plain values and non-owning pointers.
    // What the strategy remembers about the current turn (orders are only queued while issuing, not executed).
    Territory* deployBase;                // strongest territory, where this turn's reinforcements go
    int deployedArmies;                   // armies queued in the Deploy order of this turn
    bool deployedThisTurn;                // true once the Deploy of this turn was issued
    int lastOrderCount;                   // size of the OrdersList after our last order (used to spot a new turn)
    std::vector<Territory*> usedSources;  // territories that already advanced this turn

    // Forgets everything about the previous turn
    void startNewTurn();

public:
    // Grading sheet 1.2.9: constructor, copy constructor, assignment operator and destructor
    AggressivePlayerStrategy();
    AggressivePlayerStrategy(const AggressivePlayerStrategy& other);
    AggressivePlayerStrategy& operator=(const AggressivePlayerStrategy& other);
    ~AggressivePlayerStrategy() override;

    bool issueOrder(Player* player) override;
    std::vector<Territory*> toAttack(Player* player) override;
    std::vector<Territory*> toDefend(Player* player) override;
    PlayerStrategy* clone() const override;
    const char* getName() const override;
};

//Minou's
class NeutralPlayerStrategy : public PlayerStrategy {
public:
    bool issueOrder(Player* player) override;
    std::vector<Territory*> toAttack(Player* player) override;
    std::vector<Territory*> toDefend(Player* player) override;
    PlayerStrategy* clone() const override;
    const char* getName() const override;
};

class BenevolentPlayerStrategy : public PlayerStrategy {
    friend class GameEngine;
    private:
        int territoriesCount;
        int totalTroopsCount;
        int avgTroopsCount;
        int usedReinforcements;
        Territory* weakestTerritory;
        int lastOrderCount;
        std::vector<Territory*> plannedAdvanceSources;
        std::vector<Territory*> plannedAdvanceTargets;
        std::vector<int> plannedAdvanceArmies;
        std::vector<Territory*> plannedDeployTargets;
        std::vector<int> plannedDeployArmies;

    public:
        BenevolentPlayerStrategy();
        BenevolentPlayerStrategy(const BenevolentPlayerStrategy& other);
        BenevolentPlayerStrategy& operator=(const BenevolentPlayerStrategy& other);
        ~BenevolentPlayerStrategy() override;

        bool issueOrder(Player* player) override;
        std::vector<Territory*> toAttack(Player* player) override; // doesn't do anything
        std::vector<Territory*> toDefend(Player* player) override;
        PlayerStrategy* clone() const override;
        const char* getName() const override;
};

class CheaterPlayerStrategy : public PlayerStrategy {
    private:
        bool cheatedThisTurn;

    public:
        CheaterPlayerStrategy();

        CheaterPlayerStrategy(
            const CheaterPlayerStrategy& other);

        CheaterPlayerStrategy& operator=(
            const CheaterPlayerStrategy& other);

        ~CheaterPlayerStrategy() override;

        bool issueOrder(Player* player) override;

        std::vector<Territory*> toAttack(Player* player) override;

        std::vector<Territory*> toDefend(Player* player) override;

        PlayerStrategy* clone() const override;

        const char* getName() const override;

        void resetForTurn() override;
    };

} // namespace Warzone

#endif