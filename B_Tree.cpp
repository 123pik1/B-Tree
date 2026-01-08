#include "B_Tree.hpp"

#include <algorithm>
#include <iostream>
#include <span>

using namespace std;

B_Tree::B_Tree(string filename, string dataFilename)
    : filename(filename), dataFilename(dataFilename) {
  infoToReturn.pageSavesCounter = 0;
  infoToReturn.pageReadCounter = 0;
  treeFile = initFile();
  dataFile = initDataFile();
  treeFile.seekg(0, ios::beg);
  POINTER rootPointer;
  treeFile.read(reinterpret_cast<char *>(&rootPointer), sizeof(POINTER));
  treeFile.read(reinterpret_cast<char *>(&nodeCounter), sizeof(POINTER));
  // treeFile.read(reinterpret_cast<char *>(&nmbCounter), sizeof(nmbCounter));
  root = loadTreeNode(rootPointer);
}

B_Tree::~B_Tree() {
  saveMetaData();
  treeFile.close();
  dataFile.close();
}

void B_Tree::saveMetaData() {
  if (!treeFile.is_open())
    treeFile = initFile();
  treeFile.seekp(0, ios::beg);
  treeFile.write(reinterpret_cast<const char *>(&root.self), sizeof(POINTER));
  treeFile.write(reinterpret_cast<const char *>(&nodeCounter), sizeof(POINTER));
  treeFile.write(reinterpret_cast<const char *>(&nmbCounter),
                 sizeof(nmbCounter));
}

// otwiera plik - jeżeli jest nowy od razu tworzy i zapisuje w nim bazowe
// wartości
fstream B_Tree::initFile() {
  fstream file(filename, ios::binary | ios::in | ios::out);
  if (!file.is_open()) {
    ofstream createFile(filename);
    createFile.close();
    file.open(filename, ios::binary | ios::in | ios::out);
    initNode(root);
    POINTER basePointerForRoot = 0;
    POINTER initialNodeCounter = 1;
    file.write(reinterpret_cast<const char *>(&basePointerForRoot),
               sizeof(POINTER));
    file.write(reinterpret_cast<const char *>(&initialNodeCounter),
               sizeof(POINTER));
    saveTreeNode(root);
  }
  return file;
}

fstream B_Tree::initDataFile() {
  fstream file(dataFilename, ios::binary | ios::in | ios::out);
  if (!file.is_open()) {
    ofstream createFile(dataFilename);
    createFile.close();
    file.open(dataFilename, ios::binary | ios::in | ios::out);
  }
  return file;
}

// Struktura zserializowanego rekordu:
// - liczba rekordów
// - liczba pointerów
// - tablica z pointerami do rekordów (rekordy uzupełnione 0 gdy mniejsze niż
// MAX_STRING_LEN)
//      - adres rekordu w pliku z rekordami
//      - klucz
// - tablica z pointerami

void B_Tree::saveTreeNode(TreeNode node) {

  if (!treeFile.is_open()) {
    treeFile = initFile();
  }

  // ustawia pointer na początek node'a który jest zapisywany
  treeFile.seekp(CALCULATE_REAL_POS(node.self), ios::beg);

  // zapisanie liczby rekordow
  treeFile.write(reinterpret_cast<const char *>(&node.numRecords),
                 sizeof(node.numRecords));
  treeFile.write(reinterpret_cast<const char *>(&node.numPointers),
                 sizeof(node.numPointers));

  // zapisanie rekordow
  for (NumberPtr &num : node.records) {
    // zapis wartości rekordu do pliku
    treeFile.write(reinterpret_cast<const char *>(&num.pointerToNumber),
                   sizeof(num.pointerToNumber));

    // zapis klucza
    treeFile.write(reinterpret_cast<const char *>(&num.key), sizeof(num.key));
  }

  treeFile.write(reinterpret_cast<const char *>(node.pointers.data()),
                 node.pointers.size() * sizeof(POINTER));

  infoToReturn.pageSavesCounter++;
}

TreeNode B_Tree::loadTreeNode(POINTER position) {
  TreeNode node = {};
  node.self = position;
  if (!treeFile.is_open())
    treeFile = initFile();
  treeFile.seekg(CALCULATE_REAL_POS(position), ios::beg);

  // odczyt liczby rekordów
  treeFile.read(reinterpret_cast<char *>(&node.numRecords),
                sizeof(node.numRecords));
  treeFile.read(reinterpret_cast<char *>(&node.numPointers),
                sizeof(node.numPointers));

  // odczyt rekordów
  for (NumberPtr &num : node.records) {
    // odczyt wartości rekordu
    // string value(MAX_STRING_LEN, '\0');
    // file.read(&value[0], MAX_STRING_LEN);
    // size_t nullPos = value.find('\0');
    // usuniecie nullow z konca wartosci
    // if (nullPos != string::npos)
    // value = value.substr(0, nullPos);
    // num.setNumberString(value);

    treeFile.read(reinterpret_cast<char *>(&num.pointerToNumber),
                  sizeof(num.pointerToNumber));

    // odczyt klucza
    treeFile.read(reinterpret_cast<char *>(&num.key), sizeof(num.key));
  }

  treeFile.read(reinterpret_cast<char *>(node.pointers.data()),
                node.pointers.size() * sizeof(POINTER));

  infoToReturn.pageReadCounter++;
  return node;
}

// Zapisuje liczbe do pliku z rekordami
POINTER B_Tree::saveNumber(Number nmb) {
  if (!dataFile.is_open())
    dataFile = initDataFile();

  dataFile.seekp(0, ios::end);
  POINTER position = dataFile.tellp() / NUMBER_SIZE;
  string value = nmb.getNumberString().substr(0, MAX_STRING_LEN);
  value.append(MAX_STRING_LEN - value.size(), '\0');
  dataFile.write(value.c_str(), MAX_STRING_LEN);
  dataFile.write(reinterpret_cast<const char *>(&nmb.key), sizeof(nmb.key));

  return position;
}

// wczytuje liczbe z pliku z rekordami
Number B_Tree::loadNumber(POINTER position) {
  if (!dataFile.is_open())
    dataFile = initDataFile();
  dataFile.seekg(position * NUMBER_SIZE, ios::beg);
  char buffer[MAX_STRING_LEN];
  dataFile.read(buffer, MAX_STRING_LEN);
  unsigned int key;
  dataFile.read(reinterpret_cast<char *>(&key), sizeof(key));
  return Number(string(buffer), key);
}

FINDING_RESPONSE B_Tree::findByKey(unsigned int key) {
  vector<TreeNode> nodesOnWay;
  TreeNode node = root;
  nodesOnWay.push_back(node);
  pair<bool, int> inNode = findInNode(node, key);

  while (inNode.second != -1) {
    // zwraca wartość gdy liczba zostanie znaleziona
    if (inNode.first)
      return FINDING_RESPONSE(nodesOnWay, node.records[inNode.second]);
    // jeżeli nie, idzie dalej
    node = loadTreeNode(node.pointers[inNode.second]);
    nodesOnWay.push_back(node);
    inNode = findInNode(node, key);
  }
  return FINDING_RESPONSE(nodesOnWay, NumberPtr{0, 0});
}

// Szuka tylko w konkretnym nodzie, node'y są małe więc przeszukiwanie liniowe
// jest dobre
// Zwraca informację czy liczba została znaleziona, oraz ewentualny adres
// kolejnego node'a lub adres liczby w nodzie
pair<bool, int> B_Tree::findInNode(TreeNode node, unsigned int key) {
  int i;
  for (i = 0; i < node.numRecords; i++) {
    if (key == node.records[i].key)
      return pair<bool, int>(true, i);
    if (key < node.records[i].key) {
      break;
    }
  }
  if (node.numPointers == 0)
    return pair<bool, int>(false, -1);

  return pair<bool, int>(false, i);
}

void B_Tree::addToTree(Number nmb) {
  FINDING_RESPONSE response = findByKey(nmb.key);
  // czy istnieje
  if (response.second.key != 0) {
    throw ALREADY_EXISTS;
  }
  TreeNode node = loadTreeNode(response.first.back().self);
  POINTER numberPos = saveNumber(nmb);
  NumberPtr nmbPtr = {numberPos, nmb.key};
  // jeżeli się zmieści w tym nodzie, dodaj do tego node'a
  if (node.numRecords < MAX_RECORDS) {
    simpleAddition(nmbPtr, node);
  } else if (compensationAddtion(nmbPtr, 0, response) == FAILURE) {
    splitAddition(nmbPtr, response, 0);
  }
}

CompensationResult B_Tree::compensationAddtion(NumberPtr nmb,
                                               POINTER newPointer,
                                               FINDING_RESPONSE place) {
  vector<TreeNode> wayFromRoot = place.first;
  // jeżeli root to failure
  if (wayFromRoot.size() < 2)
    return FAILURE;

  // załadowanie aktualnego rodzica oraz node'a (mogły się zdezaktualizować)
  TreeNode parent = loadTreeNode(wayFromRoot[wayFromRoot.size() - 2].self);
  TreeNode node = loadTreeNode(wayFromRoot[wayFromRoot.size() - 1].self);

  pair<bool, int> resp = findInNode(parent, nmb.key);
  int index = resp.second;

  // tymczasowe zwiększone tablice
  array<NumberPtr, MAX_RECORDS + 1> extendedRecs;
  array<POINTER, MAX_POINTERS + 1> extendedPtrs;

  // znalezienie punktu dodania
  int insertionPoint = 0;
  while (insertionPoint < node.numRecords &&
         node.records[insertionPoint].key < nmb.key) {
    insertionPoint++;
  }

  // zapełnienie rozszerzonych tablic
  copy(node.records.begin(), node.records.begin() + insertionPoint,
       extendedRecs.begin());
  extendedRecs[insertionPoint] = nmb;
  copy(node.records.begin() + insertionPoint, node.records.end(),
       extendedRecs.begin() + insertionPoint + 1);

  copy(node.pointers.begin(), node.pointers.begin() + insertionPoint + 1,
       extendedPtrs.begin());
  extendedPtrs[insertionPoint + 1] = newPointer;
  copy(node.pointers.begin() + insertionPoint + 1, node.pointers.end(),
       extendedPtrs.begin() + insertionPoint + 2);

  TreeNode neighbour;
  NumberPtr parentNmb;
  NumberPtr forParent;
  int indexInParent;
  CompensationResult answer = FAILURE;

  // próba rotacji w lewo
  if (index > 0) {
    neighbour = loadTreeNode(parent.pointers[index - 1]);
    if (neighbour.numRecords < MAX_RECORDS) {
      answer = LEFT;
      indexInParent = index - 1;
      parentNmb = parent.records[indexInParent];
      forParent = extendedRecs[0];

      neighbour.records[neighbour.numRecords] = parentNmb;
      neighbour.pointers[neighbour.numPointers] = extendedPtrs[0];
      neighbour.numRecords++;
      if (node.numPointers > 0)
        neighbour.numPointers++;

      parent.records[indexInParent] = forParent;

      fill(node.records.begin(), node.records.end(), NumberPtr{0, 0});
      fill(node.pointers.begin(), node.pointers.end(), 0);
      copy(extendedRecs.begin() + 1, extendedRecs.end(), node.records.begin());
      copy(extendedPtrs.begin() + 1, extendedPtrs.end(), node.pointers.begin());
    }
  }

  // próba rotacji w prawo
  if (answer == FAILURE && index < parent.numPointers - 1) {
    neighbour = loadTreeNode(parent.pointers[index + 1]);
    if (neighbour.numRecords < MAX_RECORDS) {
      answer = RIGHT;
      indexInParent = index;
      parentNmb = parent.records[indexInParent];
      forParent = extendedRecs[MAX_RECORDS];

      for (int i = neighbour.numRecords; i > 0; i--)
        neighbour.records[i] = neighbour.records[i - 1];
      for (int i = neighbour.numPointers; i > 0; i--)
        neighbour.pointers[i] = neighbour.pointers[i - 1];

      neighbour.records[0] = parentNmb;
      neighbour.pointers[0] = extendedPtrs[MAX_POINTERS];
      neighbour.numRecords++;
      if (node.numPointers > 0)
        neighbour.numPointers++;
      sort(neighbour.records.begin(),
           neighbour.records.begin() + neighbour.numRecords);
      parent.records[indexInParent] = forParent;

      fill(node.records.begin() + MAX_RECORDS, node.records.end(),
           NumberPtr{0, 0});
      fill(node.pointers.begin() + MAX_POINTERS, node.pointers.end(), 0);
      copy(extendedRecs.begin(), extendedRecs.begin() + MAX_RECORDS,
           node.records.begin());
      copy(extendedPtrs.begin(), extendedPtrs.begin() + MAX_POINTERS,
           node.pointers.begin());
    }
  }
  if (parent.self == root.self)
    root = parent;
  if (answer == FAILURE) {
    return FAILURE;
  }

  saveTreeNode(parent);
  saveTreeNode(node);
  saveTreeNode(neighbour);

  return answer;
}

void B_Tree::splitAddition(NumberPtr nmb, FINDING_RESPONSE place,
                           POINTER newPointer) {

  vector<TreeNode> wayFromRoot = place.first;

  if (wayFromRoot.size() == 1) {
    rootSplitAddition(nmb, newPointer);
    return;
  }

  TreeNode newNode;
  initNode(newNode);

  TreeNode &currentNode = wayFromRoot[wayFromRoot.size() - 2];
  TreeNode &nodeToSplit = wayFromRoot[wayFromRoot.size() - 1];

  int splitter = -1;
  for (long unsigned int i = 0; i < nodeToSplit.records.size(); i++) {
    if (nodeToSplit.records[i].key >= nmb.key) {
      splitter = i;
      break;
    }
  }
  //
  if (splitter == -1)
    splitter = MAX_RECORDS;

  // CHILDREN
  NumberPtr median;
  array<NumberPtr, MAX_RECORDS + 1> recsToSplit;
  copy(begin(nodeToSplit.records), begin(nodeToSplit.records) + splitter,
       begin(recsToSplit));
  recsToSplit[splitter] = nmb;
  copy(begin(nodeToSplit.records) + splitter, end(nodeToSplit.records),
       begin(recsToSplit) + splitter + 1);
  median = recsToSplit[MAX_RECORDS / 2];
  // Skopiowanie do dzieci
  fill(begin(nodeToSplit.records), end(nodeToSplit.records), NumberPtr{0, 0});
  copy(begin(recsToSplit), begin(recsToSplit) + MAX_RECORDS / 2,
       begin(nodeToSplit.records));
  copy(begin(recsToSplit) + MAX_RECORDS / 2 + 1, end(recsToSplit),
       begin(newNode.records));
  // Przypisanie odpowiedniej liczby rekordów
  newNode.numRecords = MAX_RECORDS / 2;
  nodeToSplit.numRecords = MAX_RECORDS / 2;
  // kopiowanie pointerów - niepotrzebne jeżeli splitujący się node jest
  //   liściem
  //
  if (newPointer != 0) {
    array<POINTER, MAX_POINTERS + 1> pointersToSplit;
    copy(begin(nodeToSplit.pointers),
         begin(nodeToSplit.pointers) + splitter + 1, begin(pointersToSplit));
    //     //??
    pointersToSplit[splitter + 1] = newPointer;
    copy(begin(nodeToSplit.pointers) + splitter + 1, end(nodeToSplit.pointers),
         begin(pointersToSplit) + splitter + 2);
    //     // Skopiowanie do dzieci
    copy(begin(pointersToSplit), begin(pointersToSplit) + MAX_POINTERS / 2 + 1,
         begin(nodeToSplit.pointers));
    copy(begin(pointersToSplit) + MAX_POINTERS / 2 + 1, end(pointersToSplit),
         begin(newNode.pointers));
    // Przypisanie odpowiedniej liczby pointerów:
    newNode.numPointers = MAX_POINTERS / 2 + 1;
    nodeToSplit.numPointers = MAX_POINTERS / 2 + 1;
  } else {
    newNode.numPointers = 0;
    nodeToSplit.numPointers = 0;
    fill(begin(newNode.pointers), end(newNode.pointers), 0);
    fill(begin(nodeToSplit.pointers), end(nodeToSplit.pointers), 0);
  }
  // SAVE CHILDREN
  saveTreeNode(newNode);
  saveTreeNode(nodeToSplit);
  //
  //   // Jeżeli currentNode jest pełny split idzie wyżej
  //   // Potrzehna jest informacja jaki pointer zapisać przy
  //   // nowym rekordzie, nowa liczba do przekazania dalej
  //   // jest medianą z currentNode'a po dodaniu nowego rekordu
  //
  //   // PARENT TREE NODE
  //   // Może zmienić aby returnował nowego node'a aby zmniejszyć liczbę
  //   odczytów z
  //   // dysku
  if (currentNode.numRecords < MAX_RECORDS) {
    //
    pair<bool, int> inParent = findInNode(currentNode, median.key);
    int insertionPoint = inParent.second;
    for (int i = currentNode.numRecords; i > insertionPoint; i--) {
      currentNode.records[i] = currentNode.records[i - 1];
    }
    currentNode.records[insertionPoint] = median;
    for (int i = currentNode.numPointers; i > insertionPoint + 1; i--) {
      currentNode.pointers[i] = currentNode.pointers[i - 1];
    }
    currentNode.pointers[insertionPoint + 1] = newNode.self;

    currentNode.numRecords++;
    currentNode.numPointers++;

    //     // SAVE NODES
    saveTreeNode(currentNode);

    if (currentNode.self == root.self) {
      root = currentNode;
    }
  } else if (currentNode.numRecords == MAX_RECORDS) {
    // The parent is full, so it needs to be split as well.
    // We recursively call splitAddition on the parent.
    // The key to insert into the parent is the 'median' from our current split.
    // The new pointer to add to the parent is the pointer to 'newNode'.
    vector<TreeNode> partialCopy(wayFromRoot.begin(), wayFromRoot.end() - 1);
    splitAddition(median, FINDING_RESPONSE(partialCopy, place.second),
                  newNode.self);
  }
}

void B_Tree::rootSplitAddition(NumberPtr nmb, POINTER newPointer) {
  // Temporary arrays to hold merged records and pointers
  array<NumberPtr, MAX_RECORDS + 1> tempRecords;
  array<POINTER, MAX_POINTERS + 1> tempPointers;

  // znalezienie insertu
  int insertionId = 0;
  while (insertionId < root.numRecords &&
         root.records[insertionId].key < nmb.key) {
    insertionId++;
  }

  // kopia rekordów
  for (int i = 0; i < insertionId; i++) {
    tempRecords[i] = root.records[i];
  }
  tempRecords[insertionId] = nmb;
  for (int i = insertionId; i < MAX_RECORDS; i++) {
    tempRecords[i + 1] = root.records[i];
  }

  // kopia pointerów
  for (int i = 0; i < insertionId + 1; i++) {
    tempPointers[i] = root.pointers[i];
  }
  tempPointers[insertionId + 1] = newPointer;
  for (int i = insertionId + 1; i < MAX_POINTERS; i++) {
    tempPointers[i + 1] = root.pointers[i];
  }

  // mediana do nowego roota
  NumberPtr median = tempRecords[D];

  // Nowy dzieciak z prawej
  TreeNode rightChild;
  initNode(rightChild);

  POINTER oldRootSelf = root.self;

  // spopulowanie prawego dzieciaka:
  rightChild.numRecords = MAX_RECORDS - D;
  copy(begin(tempRecords) + D + 1, end(tempRecords), begin(rightChild.records));
  if (newPointer != 0) {
    rightChild.numPointers = MAX_RECORDS - D + 1;
    copy(begin(tempPointers) + D + 1, end(tempPointers),
         begin(rightChild.pointers));
  } else {
    rightChild.numPointers = 0;
  }

  // nowy root
  TreeNode newRoot;
  initNode(newRoot);
  newRoot.numRecords = 1;
  newRoot.numPointers = 2;
  newRoot.records[0] = median;
  newRoot.pointers[0] = oldRootSelf;
  newRoot.pointers[1] = rightChild.self;

  fill(root.records.begin(), root.records.end(), NumberPtr{0, 0});
  fill(root.pointers.begin(), root.pointers.end(), 0);
  root.numRecords = D;
  root.numPointers = (newPointer == 0) ? 0 : D + 1;
  copy(begin(tempRecords), begin(tempRecords) + D, begin(root.records));
  if (newPointer != 0) {
    copy(begin(tempPointers), begin(tempPointers) + D + 1,
         begin(root.pointers));
  }

  // zapis zmodyfikowanych node'ów
  saveTreeNode(root);
  saveTreeNode(newRoot);
  saveTreeNode(rightChild);
  // zmiana głównego roota
  this->root = newRoot;
}

void B_Tree::initNode(TreeNode &node) {
  node.self = nodeCounter;
  node.numRecords = 0;
  node.numPointers = 0;
  nodeCounter++;
}

void B_Tree::simpleAddition(NumberPtr nmb, TreeNode &node) {
  node.records[node.numRecords] = nmb;
  node.numRecords++;
  sortInLeaf(node);
  saveTreeNode(node);
  if (node.self == root.self)
    root = node;
}

void B_Tree::sortInLeaf(TreeNode &node) {
  sort(node.records.begin(), node.records.begin() + node.numRecords);
}

void B_Tree::deleteFromTree(Number nmb) { deleteFromTree(nmb.key); }

void B_Tree::deleteFromTree(unsigned int key) {
  FINDING_RESPONSE place = findByKey(key);
  // jezeli nie istnieje to nie może usunąć
  if (place.second.key == 0)
    throw NOT_FOUND;
  TreeNode node = place.first.back();
  if (place.first.back().numPointers == 0) {
    // jak w liściu to nie ma problemu
    place.first.back() = deleteFromLeaf(key, node);
    node = place.first.back();
    balanceAfterDeletion(place);
  } else {
    vector<TreeNode> toChild;
    // ta funkcja przenosi z internala do leafa
    toChild = deleteFromInternal(key, node);
    // zmiana liczby w internalu
    place.first[place.first.size() - 1] = node;
    place.first.insert(end(place.first), begin(toChild), end(toChild));
    node = place.first[place.first.size() - 1];
    place.first.back() = deleteFromLeaf(key, node);
    node = place.first.back();
    balanceAfterDeletion(place);
  }

  // żeby usunąć nie z liścia:
  // 1. weź rekord ajmniejszy z prawej lub największy z lewej
  // 2. Jeżeli liść ma mniej rekordów niż wymagane wykonaj balancing
}

void B_Tree::balanceAfterDeletion(FINDING_RESPONSE &way) {
  TreeNode &node = way.first.back();
  if (way.first.size() == 1) {
    if (node.numRecords == 0 && node.numPointers > 0) {
      root = loadTreeNode(node.pointers[0]);
    } else {
      root = node;
    }
    return;
  }

  if (node.numRecords >= D) {
    return;
  }
  // próba kompensacji
  if (deleteCompensation(way)) {
    return;
  }

  deleteMerge(way);
}

TreeNode B_Tree::deleteFromLeaf(unsigned int key, TreeNode &node) {
  // po prostu skopiowanie liścia bez jednego rekordu w to samo miejsce
  int index = -1;
  for (int i = 0; i < node.numRecords; i++) {
    if (node.records[i].key == key) {
      index = i;
      break;
    }
  }
  for (int i = index; i < node.numRecords - 1; i++) {
    node.records[i] = node.records[i + 1];
  }
  node.numRecords--;
  saveTreeNode(node);
  return node;
}

bool B_Tree::deleteCompensation(FINDING_RESPONSE &way) {
  TreeNode &nodeToFix = way.first[way.first.size() - 1];
  TreeNode &parent = way.first[way.first.size() - 2];
  unsigned int key = nodeToFix.records[0].key;
  TreeNode sourceNode;

  pair<bool, int> place = findInNode(parent, key);
  bool compensationPossible = false;
  // Wzięcie z lewego sąsiada
  if (place.second > 0) {
    sourceNode = loadTreeNode(parent.pointers[place.second - 1]);
    if (sourceNode.numRecords > D) {
      compensationPossible = true;
      // przesunięcie rekordu z rodzica do node's wymagającego naprawy
      for (int i = nodeToFix.numRecords; i > 0; i--) {
        nodeToFix.records[i] = nodeToFix.records[i - 1];
      }
      nodeToFix.records[0] = parent.records[place.second - 1];
      nodeToFix.numRecords++;

      // przesunięcie z sąsiada do rodzica
      parent.records[place.second - 1] =
          sourceNode.records[sourceNode.numRecords - 1];

      // przesunięcie pointera z siąsiada do node'a wymagającego naprawy
      if (sourceNode.numPointers > 0) {
        for (int i = nodeToFix.numPointers; i > 0; i--) {
          nodeToFix.pointers[i] = nodeToFix.pointers[i - 1];
        }
        nodeToFix.pointers[0] = sourceNode.pointers[sourceNode.numPointers - 1];
        nodeToFix.numPointers++;
        sourceNode.numPointers--;
      }

      sourceNode.numRecords--;

      saveTreeNode(nodeToFix);
      saveTreeNode(parent);
      saveTreeNode(sourceNode);
      return true;
    }
  }
  // prawy sąsiad
  if (place.second < parent.numPointers - 1 && !compensationPossible) {
    sourceNode = loadTreeNode(parent.pointers[place.second + 1]);
    if (sourceNode.numRecords > D) {
      compensationPossible = true;
      // od rodzica do wymagającego naprawy
      nodeToFix.records[nodeToFix.numRecords++] = parent.records[place.second];

      // z sąsiada do rodzica
      parent.records[place.second] = sourceNode.records[0];
      for (int i = 0; i < sourceNode.numRecords - 1; i++) {
        sourceNode.records[i] = sourceNode.records[i + 1];
      }
      sourceNode.numRecords--;

      // przesunięcie pointerów
      if (sourceNode.numPointers > 0) {
        nodeToFix.pointers[nodeToFix.numPointers++] = sourceNode.pointers[0];
        for (int i = 0; i < sourceNode.numPointers - 1; i++) {
          sourceNode.pointers[i] = sourceNode.pointers[i + 1];
        }
        sourceNode.numPointers--;
      }

      saveTreeNode(nodeToFix);
      saveTreeNode(parent);
      saveTreeNode(sourceNode);
      return true;
    }
  }

  return false;
}

void B_Tree::deleteMerge(FINDING_RESPONSE &way) {
  if (way.first.size() < 2) {
    return;
  }

  TreeNode &nodeToFix = way.first.back();
  TreeNode &parent = way.first[way.first.size() - 2];
  int childIndex = -1;
  for (int i = 0; i < parent.numPointers; i++) {
    if (parent.pointers[i] == nodeToFix.self) {
      childIndex = i;
      break;
    }
  }

  if (childIndex == -1)
    return;
  int locInParent;

  if (childIndex > 0) {
    // merge z lewym sąsiadem
    locInParent = childIndex - 1;
    TreeNode leftChild = loadTreeNode(parent.pointers[locInParent]);

    leftChild.records[leftChild.numRecords++] = parent.records[locInParent];

    for (int i = 0; i < nodeToFix.numRecords; i++) {
      leftChild.records[leftChild.numRecords++] = nodeToFix.records[i];
    }

    if (nodeToFix.numPointers > 0) {
      for (int i = 0; i < nodeToFix.numPointers; i++) {
        leftChild.pointers[leftChild.numPointers++] = nodeToFix.pointers[i];
      }
    }

    for (int i = locInParent; i < parent.numRecords - 1; i++) {
      parent.records[i] = parent.records[i + 1];
    }
    parent.numRecords--;

    for (int i = childIndex; i < parent.numPointers - 1; i++) {
      parent.pointers[i] = parent.pointers[i + 1];
    }
    parent.numPointers--;

    // zapisanie node'ów
    saveTreeNode(leftChild);
    saveTreeNode(parent);

    // jeżeli parent był rootem -> lewe dziecko staje się rootem
    if (parent.self == root.self && parent.numRecords == 0) {
      root = leftChild;
    } else if (parent.numRecords < D && parent.self != root.self) {
      // usunięcie ostatniego elementu drogi do celu, i rekurencyjne wywołanie
      // funkcji balansującej
      vector<TreeNode> tempNodes(way.first.begin(), way.first.end() - 1);
      FINDING_RESPONSE newPath(tempNodes, way.second);
      balanceAfterDeletion(newPath);
    }
  } else {
    // merge z prawym  sąsiadem
    locInParent = childIndex;
    TreeNode rightChild = loadTreeNode(parent.pointers[locInParent + 1]);

    nodeToFix.records[nodeToFix.numRecords++] = parent.records[locInParent];

    for (int i = 0; i < rightChild.numRecords; i++) {
      nodeToFix.records[nodeToFix.numRecords++] = rightChild.records[i];
    }

    if (rightChild.numPointers > 0) {
      for (int i = 0; i < rightChild.numPointers; i++) {
        nodeToFix.pointers[nodeToFix.numPointers++] = rightChild.pointers[i];
      }
    }

    for (int i = locInParent; i < parent.numRecords - 1; i++) {
      parent.records[i] = parent.records[i + 1];
    }
    parent.numRecords--;

    for (int i = locInParent + 1; i < parent.numPointers - 1; i++) {
      parent.pointers[i] = parent.pointers[i + 1];
    }
    parent.numPointers--;

    saveTreeNode(nodeToFix);
    saveTreeNode(parent);

    if (parent.self == root.self && parent.numRecords == 0) {
      root = nodeToFix;
    } else if (parent.numRecords < D && parent.self != root.self) {
      vector<TreeNode> tempNodes(way.first.begin(), way.first.end() - 1);
      FINDING_RESPONSE newPath(tempNodes, way.second);
      balanceAfterDeletion(newPath);
    }
  }
}

vector<TreeNode> B_Tree::deleteFromInternal(unsigned int key, TreeNode &node) {
  pair<bool, int> response = findInNode(node, key);
  int index = response.second;
  // put this number in child
  pair<vector<TreeNode>, NumberPtr> fromChild = swapWithPrecursor(index, node);
  // zastąpienie w current nodzie rekordem z dziecka
  node.records[index] = fromChild.second;
  saveTreeNode(node);
  if (node.self == root.self)
    root = node;
  return fromChild.first;
}

pair<vector<TreeNode>, NumberPtr> B_Tree::swapWithPrecursor(int index,
                                                            TreeNode &node) {
  NumberPtr precursor;
  vector<TreeNode> way;
  TreeNode currentNode = loadTreeNode(node.pointers[index]);
  way.push_back(currentNode);
  while (currentNode.numPointers != 0) {
    currentNode =
        loadTreeNode(currentNode.pointers[currentNode.numPointers - 1]);
    way.push_back(currentNode);
  }
  precursor = currentNode.records[currentNode.numRecords - 1];
  currentNode.records[currentNode.numRecords - 1] = node.records[index];
  // aktualizacja node do zwrocenia
  way[way.size() - 1] = currentNode;
  return pair<vector<TreeNode>, NumberPtr>(way, precursor);
}

void B_Tree::printTree() { printNode(root, 0); }

void B_Tree::printPrefix(int level) {
  for (int i = 0; i < level; i++) {
    cout << "_-_-";
  }
}

void B_Tree::printNode(TreeNode node, int level) {
  printPrefix(level);
  cout << "==== NODE ADDRESS: " << node.self << "====" << endl;
  printPrefix(level);
  for (int i = 0; i < node.numRecords; i++) {
    cout << "__" << node.records[i].key;
  }
  cout << endl;
  printPrefix(level);
  for (int i = 0; i < node.numPointers; i++) {
    cout << node.pointers[i] << "__";
  }
  cout << endl;
  for (int i = 0; i < node.numPointers; i++) {
    printNode(loadTreeNode(node.pointers[i]), level + 1);
  }
}

POINTER B_Tree::defragmentNode(POINTER nodePtr, fstream &newTreeFile,
                               fstream &newDataFile, POINTER &newNodeCounter) {
  TreeNode node = loadTreeNode(nodePtr);
  // POINTER originalSelf = node.self;
  node.self = newNodeCounter++;

  if (node.numPointers > 0) {
    for (int i = 0; i < node.numPointers; i++) {
      node.pointers[i] = defragmentNode(node.pointers[i], newTreeFile,
                                        newDataFile, newNodeCounter);
    }
  }

  rewriteNode(node, newDataFile);
  writeNodeToFile(node, newTreeFile);

  return node.self;
}

void B_Tree::defragmentFiles() {
  pair<fstream, fstream> files = createTempFiles();
  fstream &new_treeFile = files.first;
  fstream &new_dataFile = files.second;

  POINTER newNodeCounter = 0;
  POINTER newRootSelf =
      defragmentNode(root.self, new_treeFile, new_dataFile, newNodeCounter);

  nodeCounter = newNodeCounter;

  new_treeFile.seekp(0, ios::beg);
  new_treeFile.write(reinterpret_cast<const char *>(&newRootSelf),
                     sizeof(POINTER));
  new_treeFile.write(reinterpret_cast<const char *>(&nodeCounter),
                     sizeof(POINTER));
  new_treeFile.write(reinterpret_cast<const char *>(&nmbCounter),
                     sizeof(nmbCounter));

  files.first.close();
  files.second.close();
  dataFile.close();
  treeFile.close();

  remove(filename.c_str());
  rename(TEMP_FILE_LOC_TREE, filename.c_str());
  remove(dataFilename.c_str());
  rename(TEMP_FILE_LOC_DATA, dataFilename.c_str());
  treeFile = initFile();
  dataFile = initDataFile();

  root = loadTreeNode(newRootSelf);
}

// B_Tree, datafile
pair<fstream, fstream> B_Tree::createTempFiles() {
  ofstream createTreeFile(TEMP_FILE_LOC_TREE);
  createTreeFile.close();

  fstream tree_file(TEMP_FILE_LOC_TREE, ios::binary | ios::in | ios::out);

  // Write dummy header to reserve space
  POINTER dummy_ptr = 0;
  unsigned long long dummy_ll = 0;
  tree_file.write(reinterpret_cast<const char *>(&dummy_ptr), sizeof(POINTER));
  tree_file.write(reinterpret_cast<const char *>(&dummy_ptr), sizeof(POINTER));
  tree_file.write(reinterpret_cast<const char *>(&dummy_ll),
                  sizeof(unsigned long long));

  ofstream createDataFile(TEMP_FILE_LOC_DATA);
  createDataFile.close();
  fstream data_file(TEMP_FILE_LOC_DATA, ios::binary | ios::in | ios::out);

  return make_pair(std::move(tree_file), std::move(data_file));
}

// Funkcje w sumie redundantne - potrzebne mi były do defragmentacji pliku
POINTER B_Tree::saveNumberToFile(Number nmb, fstream &file) {
  file.seekp(0, ios::end);
  POINTER position = file.tellp() / NUMBER_SIZE;
  string value = nmb.getNumberString().substr(0, MAX_STRING_LEN);
  value.append(MAX_STRING_LEN - value.size(), '\0');
  file.write(value.c_str(), MAX_STRING_LEN);
  file.write(reinterpret_cast<const char *>(&nmb.key), sizeof(nmb.key));
  return position;
}

void B_Tree::writeNodeToFile(TreeNode &node, fstream &file) {
  // ustawia pointer na początek node'a który jest zapisywany
  file.seekp(CALCULATE_REAL_POS(node.self), ios::beg);

  // zapisanie liczby rekordow
  file.write(reinterpret_cast<const char *>(&node.numRecords),
             sizeof(node.numRecords));
  file.write(reinterpret_cast<const char *>(&node.numPointers),
             sizeof(node.numPointers));

  // zapisanie rekordow
  for (NumberPtr &num : node.records) {
    // zapis wartości rekordu do pliku
    file.write(reinterpret_cast<const char *>(&num.pointerToNumber),
               sizeof(num.pointerToNumber));

    // zapis klucza
    file.write(reinterpret_cast<const char *>(&num.key), sizeof(num.key));
  }

  file.write(reinterpret_cast<const char *>(node.pointers.data()),
             node.pointers.size() * sizeof(POINTER));
}

TreeNode B_Tree::rewriteNode(TreeNode &node, fstream &new_dataFile) {
  for (int i = 0; i < node.numRecords; i++) {
    Number nmb = loadNumber(node.records[i].pointerToNumber);
    node.records[i].pointerToNumber = saveNumberToFile(nmb, new_dataFile);
  }
  return node;
}
