#include "Map.h"

#include <fstream>
#include <iostream>
#include <unordered_set>
#include <string>
using std::string;
#include <sstream> 
#include <queue>
#include <memory>
#include <stdexcept>
#include <utility>
#include <algorithm>
#include <cctype>
using std::stringstream;
#include <vector>
using std::vector;
#include <random>
#include <limits>

#include "Player.h"

namespace Warzone {

// prototypes
void updateBorderVerificationArray(int *allBordersArray, int i, int j, int sizeOfSquareArray);

/*


Territory


*/

Territory::Territory() {
    // constructor
    territoryID = 0;
    territoryName = "";
    territoryContinentID = 0;
    territoryBordersArray = nullptr;
    territoryBordersCount = 0;
    territoryPlayer = nullptr;
    territoryTroopsCount = 0;
}

// Added for assignment: copying a Territory needs its OWN borders array.
// Border pointers are references, not objects owned by this Territory.
Territory::Territory(const Territory& other) : Territory() {
    *this = other;
}

Territory& Territory::operator=(const Territory& other) {
    if(this != &other) {
        std::unique_ptr<Territory*[]> bordersArray;
        if(other.territoryBordersCount > 0 && other.territoryBordersArray != nullptr) {
            bordersArray.reset(new Territory*[other.territoryBordersCount]);
            for(int i = 0; i < other.territoryBordersCount; i++) {
                bordersArray[i] = other.territoryBordersArray[i];
            }
        }
        delete[] territoryBordersArray;
        territoryID = other.territoryID;
        territoryName = other.territoryName;
        territoryContinentID = other.territoryContinentID;
        territoryBordersCount = bordersArray ? other.territoryBordersCount : 0;
        territoryBordersArray = bordersArray.release();
        territoryPlayer = other.territoryPlayer; // Player is not owned by Territory
        territoryTroopsCount = other.territoryTroopsCount;
    }
    return *this;
}

void Territory::remakeTerritory(const Territory &oldTerritory) {
    // reconstructor after making an empty copy (used while expanding loader arrays)
    // Keep her original fields, but do not leak an old borders array.
    delete[] territoryBordersArray;
    territoryID = oldTerritory.territoryID;
    territoryName = oldTerritory.territoryName;
    territoryContinentID = oldTerritory.territoryContinentID;
    territoryBordersArray = nullptr;
    territoryBordersCount = 0;
    territoryPlayer = oldTerritory.territoryPlayer;
    territoryTroopsCount = oldTerritory.territoryTroopsCount;
}

// destructor once class lifetime ends
Territory::~Territory() {
    delete[] territoryBordersArray;
    territoryBordersArray = nullptr;
}

void Territory::territorySetup(string fileInput) {
    // should be created as the countries IDs come in
    // format ID(int) Name(string) ContinentID(int) [x y ... optional]
    stringstream ss(fileInput);
    if(!(ss >> territoryID >> territoryName >> territoryContinentID)) {
        throw std::runtime_error("Invalid country line: " + fileInput);
    }
    if(territoryID < 1 || territoryContinentID < 1 || territoryName.empty()) {
        throw std::runtime_error("Invalid country ID/name/continent: " + fileInput);
    }
    territoryTroopsCount = 1; // because there is always at least 1
}


void Territory::territoryBordersSetup(string fileInput, Territory mapAllTerritoriesArray[], int *bordersValidationArray, int totalNumberOfTerritories) {
    // format is "countryID border border [...]"
    // Keep original variables; use stringstream so multi-digit IDs, tabs and spaces work.
    stringstream ss(fileInput);
    int owningTerritoryID; // territory we are updating the borders for
    Territory* owningTerritory;
    int loopIDs; // border territories IDs
    std::vector<int> bordersFromFile;

    if(!(ss >> owningTerritoryID)) {
        throw std::runtime_error("Invalid borders line: " + fileInput);
    }
    owningTerritory = getTerritoryByID(mapAllTerritoriesArray, owningTerritoryID, totalNumberOfTerritories);
    if(owningTerritory->territoryBordersArray != nullptr) {
        throw std::runtime_error("Duplicate border line for territory");
    }
    while(ss >> loopIDs) {
        // Validate BEFORE indexing territory arrays or adjacency matrix.
        getTerritoryByID(mapAllTerritoriesArray, loopIDs, totalNumberOfTerritories);
        if(loopIDs == owningTerritoryID ||
           std::find(bordersFromFile.begin(), bordersFromFile.end(), loopIDs) != bordersFromFile.end()) {
            throw std::runtime_error("Self/duplicate border in: " + fileInput);
        }
        bordersFromFile.push_back(loopIDs);
    }
    if(!ss.eof()) {
        throw std::runtime_error("Non-numeric border in: " + fileInput);
    }

    int numberOfBorders = static_cast<int>(bordersFromFile.size());
    std::unique_ptr<Territory*[]> bordersArray(new Territory*[numberOfBorders]);
    for(int i = 0; i < numberOfBorders; i++) {
        loopIDs = bordersFromFile[i];
        // get the pointer to address of the bordering country by their ID
        bordersArray[i] = getTerritoryByID(mapAllTerritoriesArray, loopIDs, totalNumberOfTerritories);
        // update the borders validation array
        updateBorderVerificationArray(bordersValidationArray, owningTerritoryID, loopIDs, totalNumberOfTerritories);
    }
    owningTerritory->territoryBordersArray = bordersArray.release();
    owningTerritory->territoryBordersCount = numberOfBorders;
}

Territory* Territory::getTerritoryByID(Territory allCountriesArray[], int IDinput, int numberOfTerritories) {
    // assuming they use ID number (starts at 1), not the array position
    if(allCountriesArray == nullptr || IDinput < 1 || IDinput > numberOfTerritories) {
        throw std::out_of_range("Territory ID out of bounds: " + std::to_string(IDinput));
    }
    int arrayID = IDinput - 1;
    // returns address of the territory
    if(allCountriesArray[arrayID].territoryID != IDinput) {
        throw std::runtime_error("Territory IDs must match country file positions");
    }
    return &allCountriesArray[arrayID];
}



void Territory::territoryUpdatePlayer(Player* player) {
    territoryPlayer = player;
}

// Increases and decreases are separate operations.
void Territory::territoryIncreaseTroops(int numberIncrease) {
    territoryTroopsCount += numberIncrease;
}

void Territory::territoryDecreaseTroops(int numberDecrease) {
    territoryTroopsCount -= numberDecrease;
}

// TODO subject to change
void Territory::territoryConqueredBy()  {
    // TODO 
    // 1. Calculated fight between 2 countries, if win this will be in the call list
    // 2. Decrease current country troop to 0
    // 3. Change player pointer to new player and update whatever is needed (continent?)
    // 4. Decrease other country troopsCount from (afterWinCount) to 1
    // 5. Increase current country troopsCount to (afterWinCount - 1)
};

void Territory::displayInfo() const {
    std::cout << territoryID << "(ID) - Name: " << territoryName << " - ContinentID: " << territoryContinentID
              << " - Player: " << (territoryPlayer ? territoryPlayer->getName() : "Unassigned")
              << " - BorderCount: " << territoryBordersCount << " - Troops: " << territoryTroopsCount << std::endl;
    std::cout << "Borders list: ";
    for(int i = 0; i < territoryBordersCount && territoryBordersArray != nullptr; i++) {
        if(territoryBordersArray[i] != nullptr)
            std::cout << i+1 << "-" << territoryBordersArray[i]->territoryName << " - TroopsCount: " << territoryBordersArray[i]->territoryTroopsCount << "   ";
    }
    std::cout << std::endl;
}

std::ostream& operator<<(std::ostream& out, const Territory& territory) {
    out << "Territory " << territory.territoryID << ": " << territory.territoryName
        << " (continent " << territory.territoryContinentID << ", armies " << territory.territoryTroopsCount << ")";
    return out;
}

// pointer to first element of array, and that's a 2D array, decayed to 1D logic & it works
void updateBorderVerificationArray(int *allBordersArray, int i, int j, int sizeOfSquareArray) {
    // because the parameter passed is the countryID, not actual arrayID
    int iActual = i - 1;
    int jActual = j - 1;

    // iActual = row, jActual = column so
    // row * size of row + column
    if(allBordersArray == nullptr || iActual < 0 || jActual < 0 ||
       iActual >= sizeOfSquareArray || jActual >= sizeOfSquareArray) {
        throw std::out_of_range("Border verification array index outside map");
    }
    allBordersArray[iActual*sizeOfSquareArray + jActual] = 1;
}

/*


Continents


*/

Continent::Continent() {
    // constructor
    continentID = 0;
    continentName = "";
    continentControlBonus = 0;
    continentTerritoriesArray = nullptr;
    continentTerritoriesCount = 0;
};

Continent::Continent(const Continent& other) : Continent() {
    *this = other;
}

Continent& Continent::operator=(const Continent& other) {
    if(this != &other) {
        std::unique_ptr<Territory*[]> innerTerritories;
        if(other.continentTerritoriesCount > 0 && other.continentTerritoriesArray != nullptr) {
            innerTerritories.reset(new Territory*[other.continentTerritoriesCount]);
            for(int i = 0; i < other.continentTerritoriesCount; i++) {
                innerTerritories[i] = other.continentTerritoriesArray[i];
            }
        }
        delete[] continentTerritoriesArray;
        continentID = other.continentID;
        continentName = other.continentName;
        continentControlBonus = other.continentControlBonus;
        continentTerritoriesCount = innerTerritories ? other.continentTerritoriesCount : 0;
        continentTerritoriesArray = innerTerritories.release();
    }
    return *this;
}

void Continent::remakeContinent(const Continent &oldContinent) {
    // reconstructor after making an empty copy
    delete[] continentTerritoriesArray;
    continentID = oldContinent.continentID;
    continentName = oldContinent.continentName;
    continentControlBonus = oldContinent.continentControlBonus;
    continentTerritoriesArray = nullptr;
    continentTerritoriesCount = 0;
}



Continent::~Continent() {
    // destructor
    delete[] continentTerritoriesArray;
    continentTerritoriesArray = nullptr;
}

void Continent::continentSetup(string fileInput, int continentIDInput) {
    if(fileInput == "\n" || fileInput == "") {
        return;
    }
    continentTerritoriesCount = 0;
    continentID = continentIDInput;
    stringstream ss(fileInput);
    if(!(ss >> continentName >> continentControlBonus) || continentControlBonus <= 0) {
        throw std::runtime_error("Invalid continent line: " + fileInput);
    }
}



void Continent::continentTerritoriesCountingSetup(Continent mapAllContinentsArray[], int mapTotalContinentsNumber, Territory mapAllTerritoriesArray[], int mapTotalTerritoriesNumber) {
    int countingTerritories = 0;
    int owningContinentID = 0; // territory continent being counted
    Continent* owningContinent;

    // Pseudocode version:
    // 1. reset the territory count for each continent
    // 2. loop through the array once and count the territories of each continent
    // 3. update the matching continent's territory count
    // Fix: countries do NOT have to be grouped by continent in the map file.
    for(int i = 0; i < mapTotalContinentsNumber; i++) {
        mapAllContinentsArray[i].continentTerritoriesCount = 0;
    }
    for(int i = 0; i < mapTotalTerritoriesNumber; i++) {
        owningContinentID = mapAllTerritoriesArray[i].territoryContinentID;
        owningContinent = getContinentByID(mapAllContinentsArray, owningContinentID, mapTotalContinentsNumber);
        owningContinent->continentTerritoriesCount++;
        countingTerritories++;
    }
    (void)countingTerritories;
}



void Continent::continentTerritoriesListingSetup(Territory mapAllTerritoriesArray[], int mapTotalTerritoriesNumber) {
    int innerTerritoriesArrayIndex = 0;
    std::unique_ptr<Territory*[]> innerTerritories(new Territory*[continentTerritoriesCount]);
    
    for(int i = 0; i < mapTotalTerritoriesNumber; i++) {
        if((mapAllTerritoriesArray + i) -> territoryContinentID == continentID) {
            innerTerritories[innerTerritoriesArrayIndex] = &mapAllTerritoriesArray[i];
            innerTerritoriesArrayIndex++;
        }
        if(innerTerritoriesArrayIndex == continentTerritoriesCount) {
            break; // stop looping thru rest of array if all territories are filled
        }
    }
    delete[] continentTerritoriesArray;
    continentTerritoriesArray = innerTerritories.release();
};

Continent* Continent::getContinentByID(Continent mapAllContinentsArray[], int continentIDSearch, int mapTotalContinentsNumber) {
    if(mapAllContinentsArray == nullptr || continentIDSearch < 1 || continentIDSearch > mapTotalContinentsNumber) {
        throw std::out_of_range("Invalid continent ID: " + std::to_string(continentIDSearch));
    }
    int arrayID = continentIDSearch - 1;
    return &mapAllContinentsArray[arrayID];
}

void Continent::displayInfo() const {
    std::cout << continentID << "(ID) - Name:" << continentName << " - TerritoryCount: " << continentTerritoriesCount << std::endl;
    for(int i = 0; i < continentTerritoriesCount && continentTerritoriesArray != nullptr; i++) {
        Territory* territory = continentTerritoriesArray[i];
        if(territory != nullptr)
            std::cout << "TerritoryName: " << territory->territoryName << " - Player: "
                      << (territory->territoryPlayer ? territory->territoryPlayer->getName() : "Unassigned") << std::endl;
    }
}

std::ostream& operator<<(std::ostream& out, const Continent& continent) {
    out << "Continent " << continent.continentID << ": " << continent.continentName
        << " (" << continent.continentTerritoriesCount << " territories)";
    return out;
}



/*


Map


*/

Map::Map() {
    // constructor
    mapAllContinents = nullptr;
    mapAllContinentsCount = 0;
    mapAllTerritories = nullptr;
    mapAllTerritoriesCount = 0;
    allBordersArrayValidation = nullptr;
}

Map::~Map() {
    // destructor
    delete[] mapAllContinents;
    mapAllContinents = nullptr;
    delete[] mapAllTerritories;
    mapAllTerritories = nullptr;
    delete [] allBordersArrayValidation;
    allBordersArrayValidation = nullptr;
}

// Deep copy required by assignment: internal border pointers must be mapped to THIS map.
Map::Map(const Map& other) : Map() {
    std::unique_ptr<Territory[]> territoriesArrayLoading(new Territory[other.mapAllTerritoriesCount]);
    std::unique_ptr<Continent[]> continentsArrayLoading(new Continent[other.mapAllContinentsCount]);
    std::unique_ptr<int[]> edgesBordersVerificationArray;
    if(other.mapAllTerritoriesCount > 0 && other.allBordersArrayValidation != nullptr) {
        edgesBordersVerificationArray.reset(new int[other.mapAllTerritoriesCount * other.mapAllTerritoriesCount]);
        std::copy(other.allBordersArrayValidation,
                  other.allBordersArrayValidation + other.mapAllTerritoriesCount * other.mapAllTerritoriesCount,
                  edgesBordersVerificationArray.get());
    }
    for(int i = 0; i < other.mapAllTerritoriesCount; i++) {
        territoriesArrayLoading[i] = other.mapAllTerritories[i];
    }
    for(int i = 0; i < other.mapAllContinentsCount; i++) {
        continentsArrayLoading[i] = other.mapAllContinents[i];
    }
    // Redirect pointers from the original graph into the freshly copied graph.
    for(int i = 0; i < other.mapAllTerritoriesCount; i++) {
        Territory& target = territoriesArrayLoading[i];
        for(int j = 0; j < target.territoryBordersCount; j++) {
            Territory* oldPointer = other.mapAllTerritories[i].territoryBordersArray[j];
            bool found = false;
            for(int k = 0; k < other.mapAllTerritoriesCount; k++) {
                if(oldPointer == &other.mapAllTerritories[k]) {
                    target.territoryBordersArray[j] = &territoriesArrayLoading[k];
                    found = true;
                    break;
                }
            }
            if(!found) throw std::runtime_error("Invalid source map border pointer");
        }
    }
    for(int i = 0; i < other.mapAllContinentsCount; i++) {
        Continent& target = continentsArrayLoading[i];
        for(int j = 0; j < target.continentTerritoriesCount; j++) {
            Territory* oldPointer = other.mapAllContinents[i].continentTerritoriesArray[j];
            bool found = false;
            for(int k = 0; k < other.mapAllTerritoriesCount; k++) {
                if(oldPointer == &other.mapAllTerritories[k]) {
                    target.continentTerritoriesArray[j] = &territoriesArrayLoading[k];
                    found = true;
                    break;
                }
            }
            if(!found) throw std::runtime_error("Invalid source map continent pointer");
        }
    }
    mapAllContinentsCount = other.mapAllContinentsCount;
    mapAllTerritoriesCount = other.mapAllTerritoriesCount;
    mapCurrentFile = other.mapCurrentFile;
    mapAllContinents = continentsArrayLoading.release();
    mapAllTerritories = territoriesArrayLoading.release();
    allBordersArrayValidation = edgesBordersVerificationArray.release();
}

void Map::swap(Map& other) noexcept {
    std::swap(mapAllContinents, other.mapAllContinents);
    std::swap(mapAllContinentsCount, other.mapAllContinentsCount);
    std::swap(mapAllTerritories, other.mapAllTerritories);
    std::swap(mapAllTerritoriesCount, other.mapAllTerritoriesCount);
    std::swap(mapCurrentFile, other.mapCurrentFile);
    std::swap(allBordersArrayValidation, other.allBordersArrayValidation);
}

Map& Map::operator=(const Map& other) {
    if(this != &other) {
        Map copied(other);
        swap(copied);
    }
    return *this;
}

std::ostream& operator<<(std::ostream& out, const Map& map) {
    out << "Map: " << map.mapAllContinentsCount << " continents, "
        << map.mapAllTerritoriesCount << " territories";
    return out;
}

bool Map::mapLoader(string filename) {
    // Open the text file for reading
    std::ifstream f(filename);

    // Check if the file was opened successfully
    if (!f.is_open()) {
        std::cerr << "Error opening the file: " << filename << std::endl;
        return false;
    }

    string str;
    int numberOfContinents = 6; // standard risk game has 6; grows as needed
    int numberOfTerritories = 20;
    std::unique_ptr<Continent[]> continentsArrayLoading(new Continent[numberOfContinents]);
    std::unique_ptr<Territory[]> territoriesArrayLoading(new Territory[numberOfTerritories]);
    std::unique_ptr<int[]> edgesBordersVerificationArray;

    // Remove CRLF and blank/comment lines. [files] and other headers may precede continents.
    auto nextMapLine = [&]() -> bool {
        while(std::getline(f, str)) {
            if(!str.empty() && str.back() == '\r') str.pop_back();
            size_t first = str.find_first_not_of(" \t");
            if(first == string::npos) continue;
            str = str.substr(first);
            size_t last = str.find_last_not_of(" \t");
            str.erase(last + 1);
            if(str[0] == ';' || str[0] == '#' || str.rfind("//", 0) == 0) continue;
            return true;
        }
        return false;
    };

    // Temporary ownership stays in unique_ptr until loading FULLY succeeds.
    // This keeps Yuna's arrays while preventing leaks from early returns.
    try {
        // Read each line from the file until [continents]
        while(nextMapLine()) {
            if(str == "[continents]") break;
        }
        if(str != "[continents]") throw std::runtime_error("Missing [continents]");

        int continentArrayIndex = 0;
        while(nextMapLine()) {
            // enter next section
            if(str == "[countries]") break;
            if(str[0] == '[') throw std::runtime_error("Unexpected section inside [continents]");
            if(continentArrayIndex == numberOfContinents) {
                // double the array size & recopy data, then free the old one
                numberOfContinents *= 2;
                std::unique_ptr<Continent[]> tempContinentArray(new Continent[numberOfContinents]);
                for(int i = 0; i < continentArrayIndex; i++)
                    tempContinentArray[i].remakeContinent(continentsArrayLoading[i]);
                continentsArrayLoading.swap(tempContinentArray);
            }
            continentsArrayLoading[continentArrayIndex].continentSetup(str, continentArrayIndex + 1);
            continentArrayIndex++;
        }
        if(str != "[countries]" || continentArrayIndex == 0) throw std::runtime_error("Missing countries or continents");
        numberOfContinents = continentArrayIndex;

        int countryArrayIndex = 0;
        while(nextMapLine()) {
            // enter next section
            if(str == "[borders]") break;
            if(str[0] == '[') throw std::runtime_error("Unexpected section inside [countries]");
            if(countryArrayIndex == numberOfTerritories) {
                // double the array size & recopy data, then free the old one
                numberOfTerritories *= 2;
                std::unique_ptr<Territory[]> tempTerritoryArray(new Territory[numberOfTerritories]);
                for(int i = 0; i < countryArrayIndex; i++)
                    tempTerritoryArray[i].remakeTerritory(territoriesArrayLoading[i]);
                territoriesArrayLoading.swap(tempTerritoryArray);
            }
            territoriesArrayLoading[countryArrayIndex].territorySetup(str);
            if(territoriesArrayLoading[countryArrayIndex].territoryID != countryArrayIndex + 1)
                throw std::runtime_error("Countries must have unique sequential IDs starting at 1");
            if(territoriesArrayLoading[countryArrayIndex].territoryContinentID > numberOfContinents)
                throw std::runtime_error("Country belongs to nonexistent continent");
            countryArrayIndex++;
        }
        if(str != "[borders]" || countryArrayIndex == 0) throw std::runtime_error("Missing borders or countries");
        numberOfTerritories = countryArrayIndex;

        // array of 0 and 1, when a border is added for a country add a 1 for the matching countries
        // borders[i][j] = borders[j][i]
        // can't have one way borders else map invalid
        edgesBordersVerificationArray.reset(new int[numberOfTerritories * numberOfTerritories]());
        std::vector<bool> borderLinesSeen(numberOfTerritories, false);
        while(nextMapLine()) {
            if(str[0] == '[') break; // ignore optional later sections
            stringstream line(str);
            int owningTerritoryID;
            if(!(line >> owningTerritoryID) || owningTerritoryID < 1 || owningTerritoryID > numberOfTerritories)
                throw std::runtime_error("Invalid border owner: " + str);
            if(borderLinesSeen[owningTerritoryID - 1])
                throw std::runtime_error("Duplicate border row: " + str);
            borderLinesSeen[owningTerritoryID - 1] = true;
            territoriesArrayLoading[0].territoryBordersSetup(str, territoriesArrayLoading.get(), edgesBordersVerificationArray.get(), numberOfTerritories);
        }
        for(bool seen : borderLinesSeen)
            if(!seen) throw std::runtime_error("Missing border row");

        // Close the file
        f.close();
        continentsArrayLoading[0].continentTerritoriesCountingSetup(continentsArrayLoading.get(), numberOfContinents, territoriesArrayLoading.get(), numberOfTerritories);
        for(int i = 0; i < numberOfContinents; i++) {
            (continentsArrayLoading.get() + i)->continentTerritoriesListingSetup(territoriesArrayLoading.get(), numberOfTerritories);
        } // loop through continents and add countries

        // Only replace the old map after the new map loaded successfully.
        Map loaded;
        loaded.mapCurrentFile = filename;
        loaded.mapAllContinents = continentsArrayLoading.release();
        loaded.mapAllContinentsCount = numberOfContinents;
        loaded.mapAllTerritories = territoriesArrayLoading.release();
        loaded.mapAllTerritoriesCount = numberOfTerritories;
        loaded.allBordersArrayValidation = edgesBordersVerificationArray.release();
        swap(loaded);
        return true;
    } catch(const std::exception& error) {
        std::cerr << "Invalid map file '" << filename << "': " << error.what() << std::endl;
        return false;
    }
}

bool Map::validate() const {
    /* Pseudocode checklist
    0. Check if continent or territory arrays are still nullptr/not set up
    1. Check if array index of territories matches territoryID - 1, otherwise missing territory and ID. NA for continents because continentIDs were made by me and not the map file
    1.1. Check if both territory and continent aren't invalid inputs/empty setups
    2. Check for continent names duplicates
    3. Check for territory names duplicates
    4. Check for borders having no row of 0
    5. Check for borders being bi directional, meaning border[i][j] == border[j][i]. value is 1 if they share a border, 0 if they don't
    */

    // 0
    if(mapAllContinents == nullptr || mapAllContinentsCount <= 0 ||
       mapAllTerritories == nullptr || mapAllTerritoriesCount <= 0 || allBordersArrayValidation == nullptr) {
        std::cout << "\n\nWarning\nInvalid map, continents not set up due to file input errors" << std::endl;
        return false;
    }
    if(mapAllTerritories == nullptr) {
        std::cout << "\n\nWarning\nInvalid map, territories not set up due to file input errors" << std::endl;
        return false;
    }

    // 1
    for(int i = 0; i < mapAllTerritoriesCount; i++) {
        if((mapAllTerritories + i) -> territoryID != i+1) {
            std::cout << "\n\nWarning\nInvalid map, mismatched index at: ";
            (mapAllTerritories + i) -> displayInfo();
            return false;
        }
    }

    // 1.1
    for(int i = 0; i < mapAllContinentsCount; i++) {
        if((mapAllContinents + i) -> continentID != i + 1
        || (mapAllContinents + i) -> continentName == "" 
        || (mapAllContinents + i) -> continentControlBonus <= 0
        || (mapAllContinents + i) -> continentTerritoriesArray == nullptr 
        || (mapAllContinents + i) -> continentTerritoriesCount == 0) {
            std::cout << "\n\nWarning\nInvalid map, continent not set up due to file input errors" << std::endl;
            return false;
        }
    }

    for(int i = 0; i < mapAllTerritoriesCount; i++) {
        if((mapAllTerritories + i) -> territoryName == "" 
        || (mapAllTerritories + i) -> territoryContinentID < 1
        || (mapAllTerritories + i) -> territoryContinentID > mapAllContinentsCount
        || (mapAllTerritoriesCount > 1 && (mapAllTerritories + i) -> territoryBordersCount == 0)
        || (mapAllTerritoriesCount > 1 && (mapAllTerritories + i) -> territoryBordersArray == nullptr)) {
            std::cout << "\n\nWarning\nInvalid map, territory not set up due to file input errors" << std::endl;
            return false;
        }
    }

    // 2
    std::unordered_set<string> uniqueContinents;
    for(int i = 0; i < mapAllContinentsCount; i++) {
        if(uniqueContinents.find((mapAllContinents + i) -> continentName) != uniqueContinents.end()) {
            std::cout << "\n\nWarning\nInvalid map, duplicate continent at: ";
            (mapAllContinents + i) -> displayInfo();
            return false; // found a duplicate
        } else {
            uniqueContinents.insert((mapAllContinents + i) -> continentName);
        }
    }

    std::unordered_set<string> uniqueTerritories;
    for(int i = 0; i < mapAllTerritoriesCount; i++) {
        if(uniqueTerritories.find((mapAllTerritories + i) -> territoryName) != uniqueTerritories.end()) {
            std::cout << "\n\nWarning\nInvalid map, duplicate territory at: ";
            (mapAllTerritories + i) -> displayInfo();
            return false; // found a duplicate
        } else {
            uniqueTerritories.insert((mapAllTerritories + i) -> territoryName);
        }
    }

    // 6. Check that every country belongs to one and only one continent.
    std::vector<int> membership(mapAllTerritoriesCount, 0);
    for(int i = 0; i < mapAllContinentsCount; i++) {
        const Continent& continent = mapAllContinents[i];
        for(int j = 0; j < continent.continentTerritoriesCount; j++) {
            Territory* territory = continent.continentTerritoriesArray[j];
            bool found = false;
            for(int k = 0; k < mapAllTerritoriesCount; k++) {
                if(territory == &mapAllTerritories[k]) {
                    if(territory->territoryContinentID != continent.continentID) return false;
                    membership[k]++;
                    found = true;
                    break;
                }
            }
            if(!found) return false;
        }
    }
    for(int i = 0; i < mapAllTerritoriesCount; i++) {
        if(membership[i] != 1) {
            std::cout << "Invalid map, territory does not belong to exactly one continent\n";
            return false;
        }
    }


    for (int i = 0; i < mapAllTerritoriesCount; ++i) {
        for (int j = i + 1;
            j < mapAllTerritoriesCount; ++j) {

            int n = mapAllTerritoriesCount;

            if (allBordersArrayValidation[i*n+j] !=
                allBordersArrayValidation[j*n+i]) {
                return false;
            }
        }
    }
    
    // 7. BFS: whole map must be connected, and every continent a connected subgraph.
    auto isConnected = [&](int continentID) -> bool {
        std::vector<bool> visited(mapAllTerritoriesCount, false);
        std::queue<int> queueTerritories;
        int startingTerritory = -1;
        int expectedTerritories = 0;
        for(int i = 0; i < mapAllTerritoriesCount; i++) {
            if(continentID == 0 || mapAllTerritories[i].territoryContinentID == continentID) {
                expectedTerritories++;
                if(startingTerritory == -1) startingTerritory = i;
            }
        }
        if(startingTerritory == -1) return false;
        visited[startingTerritory] = true;
        queueTerritories.push(startingTerritory);
        int visitedCount = 0;
        while(!queueTerritories.empty()) {
            int i = queueTerritories.front();
            queueTerritories.pop();
            visitedCount++;
            for(int j = 0; j < mapAllTerritoriesCount; j++) {
                bool connected = allBordersArrayValidation[i * mapAllTerritoriesCount + j] == 1;
                bool withinContinent = continentID == 0 || mapAllTerritories[j].territoryContinentID == continentID;
                if(connected && withinContinent && !visited[j]) {
                    visited[j] = true;
                    queueTerritories.push(j);
                }
            }
        }
        return visitedCount == expectedTerritories;
    };
    if(!isConnected(0)) {
        std::cout << "Invalid map, the whole map is not a connected graph\n";
        return false;
    }
    for(int i = 0; i < mapAllContinentsCount; i++) {
        if(!isConnected(mapAllContinents[i].continentID)) {
            std::cout << "Invalid map, continent " << mapAllContinents[i].continentName << " is disconnected\n";
            return false;
        }
    }
    return true;
}

// Small display helpers preserve Yuna's original MapDriver calls.
void Map::displayBelongToContinent(const Territory* territory) const {
    if(territory == nullptr || mapAllContinents == nullptr ||
       territory->territoryContinentID < 1 ||
       territory->territoryContinentID > mapAllContinentsCount) {
        std::cout << "Invalid territory/continent\n";
        return;
    }
    const Continent& continent = mapAllContinents[territory->territoryContinentID - 1];
    std::cout << territory->territoryName << " belongs to " << continent.continentName << std::endl;
}

void Map::displayBelongToPlayer(const Territory* territory) const {
    if(territory == nullptr) return;
    std::cout << "  " << territory->territoryName
              << " - Armies: " << territory->territoryTroopsCount << std::endl;
}

void Map::displayAllInfo() const {
    for(int i = 0; i < mapAllContinentsCount; i++) {
        (mapAllContinents + i) -> displayInfo();
    }
    for(int i = 0; i < mapAllTerritoriesCount; i++) {
        (mapAllTerritories + i) -> displayInfo();
    }
};

void Map::distributeMap(const vector<Player*> &players) {
    // get players, loop thru them and assign them territories
    if (players.empty()) {
        return;
    }

    for (int i = 0; i < mapAllTerritoriesCount; i++) {
        int playerIndex = i % players.size(); // mod to keep it looping among the players
        Player* owner = players[playerIndex];
        if(owner == nullptr) continue;
        (mapAllTerritories + i) -> territoryUpdatePlayer(owner);
        // Update the Player's own collection too; avoid duplicate pointers.
        auto alreadyOwned = owner->getTerritories();
        if(std::find(alreadyOwned.begin(), alreadyOwned.end(), mapAllTerritories + i) == alreadyOwned.end())
            owner->addTerritory(mapAllTerritories + i);
    }
};

vector<Territory*> Map::getTerritoriesToDefend(const Player* player) const {
    // logic: territories have pointers to player objects, just check for territory's player, if they're equal add them, won't have duplicates
    vector<Territory*> territoriesToDefend;
    for (int i = 0; i < mapAllTerritoriesCount; i++) {
        if ((mapAllTerritories+i)->territoryPlayer == player) {
            territoriesToDefend.push_back(&(*(mapAllTerritories+i)));
        }
    }
    return territoriesToDefend;
};

vector<Territory*> Map::getTerritoriesToAttack(const Player* player) const {
    // Enemy territories adjacent to at least one of the player's own territories.
    vector<Territory*> territoriesToAttack;
    std::unordered_set<Territory*> uniqueTerritories;
    if(player == nullptr) return territoriesToAttack;
    for(int i = 0; i < mapAllTerritoriesCount; i++) {
        const Territory& territory = mapAllTerritories[i];
        if(territory.territoryPlayer != player) continue;
        for(int j = 0; j < territory.territoryBordersCount; j++) {
            Territory* neighboringTerritory = territory.territoryBordersArray[j];
            if(neighboringTerritory != nullptr && neighboringTerritory->territoryPlayer != player &&
               uniqueTerritories.insert(neighboringTerritory).second)
                territoriesToAttack.push_back(neighboringTerritory);
        }
    }
    return territoriesToAttack;
}

// Required separate MapLoader class, using Yuna's existing Map::mapLoader method.
MapLoader::MapLoader() = default;
MapLoader::MapLoader(const MapLoader& other) = default;
MapLoader& MapLoader::operator=(const MapLoader& other) = default;
MapLoader::~MapLoader() = default;

Map* MapLoader::loadMap(const std::string& filename) const {
    std::unique_ptr<Map> map(new Map());
    if(!map->mapLoader(filename) || !map->validate()) return nullptr;
    return map.release(); // caller owns this pointer
}

std::ostream& operator<<(std::ostream& out, const MapLoader&) {
    return out << "MapLoader (Domination .map files)";
}

}