#ifndef B_TREE_DEFINITION
#define B_TREE_DEFINITION
// Number of block in memory
#define POINTER unsigned int
#define FINDING_RESPONSE std::pair<std::vector<TreeNode>, NumberPtr>
#define ALREADY_EXISTS 2
#define COMPENSATION_FAILURE 3
#define NOT_FOUND 4
#define CALCULATE_REAL_POS(pos)                                                \
  pos *SIZE_OF_TREE_NODE + sizeof(POINTER) + sizeof(POINTER) +                 \
      sizeof(unsigned long long)

#define NUMBER_SIZE (MAX_STRING_LEN * sizeof(char) + sizeof(unsigned int))

#define LEFT_NEIGHBOUR(nmb) nmb - 1
#define RIGHT_NEIGHBOUR(nmb) nmb + 1
#define LEFT_PARENT(nmb) nmb - 1
#define RIGHT_PARENT(nmb) nmb

#include "Number.hpp"
#include <array>
#include <fstream>
#include <string>
#include <vector>

#define TEMP_FILE_LOC "temp/"
#define TEMP_FILE_LOC_TREE "tree_temp.bin"
#define TEMP_FILE_LOC_DATA "data_temp.bin"

const int D = 2;
const int MAX_RECORDS = D * 2;
const int MAX_POINTERS = MAX_RECORDS + 1;
const int MAX_STRING_LEN = 100;
const size_t SIZE_OF_NUMBER =
    sizeof(int) + sizeof(POINTER); // key + POINTER in Number len
const long int SIZE_OF_TREE_NODE =
    MAX_RECORDS * SIZE_OF_NUMBER + MAX_POINTERS * sizeof(POINTER) +
    sizeof(int) + sizeof(int); // POINTER to self is skippable

typedef struct {
  int pageSavesCounter;
  int pageReadCounter;
  bool doContinue;
} TreeReturn;

typedef enum { FAILURE, LEFT, RIGHT } CompensationResult;

// typedef NumberPtr _NumberPtr;

typedef struct _NumberPtr {
  POINTER pointerToNumber;
  unsigned int key;

  bool operator<(const _NumberPtr &other) const {
    return this->key < other.key;
  }
} NumberPtr;

typedef struct {
  int numRecords;
  int numPointers;
  POINTER self;
  std::array<NumberPtr, MAX_RECORDS> records;
  std::array<POINTER, MAX_POINTERS> pointers;
} TreeNode;

class B_Tree {
private:
  POINTER nodeCounter = 0;
  // Czy ta wartość jest potrzebna????
  unsigned long long nmbCounter = 0;
  std::string filename;
  std::string dataFilename;
  TreeNode root;
  TreeReturn infoToReturn;

  std::fstream dataFile;
  std::fstream treeFile;

  // to zawsze jest jedna operacja zapisu
  void saveTreeNode(TreeNode node);
  POINTER saveNumber(Number nmb);
  Number loadNumber(POINTER position);
  // to zawsze jest jedna operacja odczytu
  TreeNode loadTreeNode(POINTER position);

  std::fstream initFile();
  std::fstream initDataFile();

  // zwraca wektor node'ów przez które przeszedł oraz instancje znalezionej
  // liczby jezeli nie znaleziono liczby zwraca w tym miejscu liczbę z pustą
  // wartością
  FINDING_RESPONSE findByKey(unsigned int key);

  // sprawdzenie konkretnego node'a w razie nie znalezienia zwrocenie pozycji
  // pointera w razie znalezienia zwraca true oraz pozycję tego klucza jeżeli
  // node jest liściem i nie znajdzie klucza zwróci false i -1
  std::pair<bool, int> findInNode(TreeNode node, unsigned int key);

  void addToTree(Number nmb);
  void simpleAddition(NumberPtr nmb, TreeNode &node);
  // przesuwa rekord z rodzica do sąsiada, a od siebie daje do rodzica
  // u siebie zapisuje rekord dodawany, priorytet dla lewego sasiada
  CompensationResult compensationAddtion(NumberPtr nmb, POINTER newPointer,
                                         FINDING_RESPONSE place);
  // obydwaj sasiedzi pelni
  // jeżeli newPointer == 0, to oznacza że dzieli liść
  void splitAddition(NumberPtr nmb, FINDING_RESPONSE place, POINTER newPointer);
  // Kiedy split dojdzie do roota i root bedzie musial byc rozdzielony
  // wywoływane przez splitAddition
  void rootSplitAddition(NumberPtr nmb, POINTER newPointer);

  void sortInLeaf(TreeNode &leaf);

  // Init nodes - initializes localization of new file
  void initNode(TreeNode &node);

  void deleteFromTree(Number nmb);
  void deleteFromTree(unsigned int key);

  TreeNode deleteFromLeaf(unsigned int key, TreeNode &node);
  // Tylko root nie wymaga zachowania balansu
  void balanceAfterDeletion(FINDING_RESPONSE &way);

  // true - succeded, false - failed
  bool deleteCompensation(FINDING_RESPONSE &way);

  void deleteMerge(FINDING_RESPONSE &way);

  std::vector<TreeNode> deleteFromInternal(unsigned int key, TreeNode &node);

  // returns number from place to which nmb was placed - do not places this
  // number in internal node
  Number swapWithNexter(NumberPtr nmb, FINDING_RESPONSE &way);
  std::pair<std::vector<TreeNode>, NumberPtr> swapWithPrecursor(int index,
                                                                TreeNode &node);

  void printPrefix(int level);
  void printNode(TreeNode node, int level);

  void saveMetaData();

  std::pair<std::fstream, std::fstream> createTempFiles();
  TreeNode rewriteNode(TreeNode &node, std::fstream &newDataFile);
  void writeNodeToFile(TreeNode &node, std::fstream &treeFile);
  POINTER saveNumberToFile(Number nmb, std::fstream &dataFile);
  POINTER defragmentNode(POINTER nodePtr, std::fstream &newTreeFile,
                         std::fstream &newDataFile, POINTER &newNodeCounter);
  void userAdd(unsigned int key, std::string value);
  void userDelete(unsigned int key);
  void userFind(unsigned int key);
  void userActualise(unsigned int key, unsigned int newKey, std::string val);
  void populateTree(unsigned int nmbOfRecords);

public:
  explicit B_Tree(std::string filename, std::string dataFilename);
  ~B_Tree();
  TreeReturn processCommand(std::istream& input);

  void printTree();
  void defragmentFiles();

  void automaticOperations();

  void experiment1();
};

#endif
