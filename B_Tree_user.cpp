#include "B_Tree.hpp"
#include <cstdlib>
#include <ctime>
#include <iostream>
using namespace std;

#define COMMAND_TO_READ 'R'
#define COMMAND_TO_EXIT 'E'
#define COMMAND_TO_DELETE 'D'
#define COMMAND_TO_ADD 'N'
#define COMMAND_TO_PRINT 'P'
#define COMMAND_TO_DEFRAGMENT 'F'
#define COMMAND_TO_ACTUALISE 'A'
#define COMMAND_TO_POPULATE 'I'

TreeReturn B_Tree::processCommand(istream& input) {

  infoToReturn = {0, 0, true};
  char command;
  unsigned int key, newKey;
  string value;
  unsigned int nmbOfRecords;

    cout<<"podaj komende\n";
    input >> command;

  switch (command) {
  case COMMAND_TO_READ:
  cout << "SZUKANIE\n";
    cout<<"podaj klucz\n";
    input>>key;
    userFind(key);
    break;
  case COMMAND_TO_EXIT:
    infoToReturn.doContinue = false;
    break;
  case COMMAND_TO_ADD:
  cout << "DODAWANIE\n";
    cout << "podaj klucz\n";
    input>> key;
    cout << "podaj wartosc\n";
    input >> value;
    userAdd(key, value);
    break;
  case COMMAND_TO_DELETE:
     cout<<"podaj klucz\n";
    input>>key;
    userDelete(key);
    break;
  case COMMAND_TO_PRINT:
    printTree();
    break;
  case COMMAND_TO_DEFRAGMENT:
    defragmentFiles();
    break;
  case COMMAND_TO_ACTUALISE:
        cout << "podaj klucz\n";
        input >> key;
    cout << "podaj nowy klucz\n";
    input >> newKey;
    cout << "podaj nowa wartosc\n";
    input >> value;
    userActualise(key, newKey, value);
    break;
  case COMMAND_TO_POPULATE:
  cout << "podaj liczbe rekordów\n";
  input >> nmbOfRecords;
    populateTree(nmbOfRecords);
    break;
  default:
    break;
  }
  return infoToReturn;
}

void B_Tree::userFind(unsigned int key) {
  FINDING_RESPONSE found = findByKey(key);
  if (found.second.key == 0) {
    cout << "Key not found\n";
    cout << "Liczba operacji: \nodczyty: " << infoToReturn.pageReadCounter
         << "\nzapisy: " << infoToReturn.pageSavesCounter << endl;
    return;
  }
  // cout << found.second.pointerToNumber << endl;
  Number nmb = loadNumber(found.second.pointerToNumber);
  cout << "Liczba o kluczu: " << nmb.key << " to: " << nmb.getNumberString()
       << endl;
  cout << "Liczba operacji: \nodczyty: " << infoToReturn.pageReadCounter
       << "\nzapisy: " << infoToReturn.pageSavesCounter << endl;
}

void B_Tree::userAdd(unsigned int key, string str) {
  Number nmb;

  nmb.key = key;
  nmb.setNumberString(str);
  try {
    addToTree(nmb);
    cout << "Liczba dodana\nklucz: " << nmb.key
         << " wartosc:  " << nmb.getNumberString() << endl;
    cout << "Liczba operacji: \nodczyty: " << infoToReturn.pageReadCounter
         << "\nzapisy: " << infoToReturn.pageSavesCounter << endl;
  } catch (int excep) {
    cout << "Numer o tym kluczu istnieje\n";
  }
}

void B_Tree::userDelete(unsigned int key) {

  try {
    deleteFromTree(key);
    cout << "Liczba usunieta\n";
    cout << "Liczba operacji: \nodczyty: " << infoToReturn.pageReadCounter
         << "\nzapisy: " << infoToReturn.pageSavesCounter << endl;
  } catch (int excep) {
    cout << "Numer o tym  kluczu nie istnieje\n";
  }
}

void B_Tree::userActualise(unsigned int key, unsigned int newKey, string val) {
  FINDING_RESPONSE found = findByKey(key);
  if (found.second.key == 0) {
    cout << "Key not found\n";
    cout << "Liczba operacji: \nodczyty: " << infoToReturn.pageReadCounter
         << "\nzapisy: " << infoToReturn.pageSavesCounter << endl;
    return;
  }
  Number nmb = loadNumber(found.second.pointerToNumber);
  cout << "Liczba o kluczu: " << nmb.key << " to: " << nmb.getNumberString()
       << endl;
  // TODO zmiana na danie wyboru w aktualizacji
  nmb.key = newKey;
  nmb.setNumberString(val);

  deleteFromTree(key);
  addToTree(nmb);
}

void B_Tree::populateTree(unsigned int nmbOfOperations) {
  srand(time(0));

  unsigned int read = 0;
  unsigned int writes = 0;
  vector<unsigned int> inserted_keys;

  // Phase 1: Insert random keys
  cout << "--- Performing " << nmbOfOperations << " random insertions ---"
       << endl;
  for (unsigned int i = 0; i < nmbOfOperations; i++) {
    unsigned int key = rand() % (nmbOfOperations * 10) + 1;
    try {
      addToTree(Number("1", key));
      inserted_keys.push_back(key);
      read += infoToReturn.pageReadCounter;
      writes += infoToReturn.pageSavesCounter;
      infoToReturn.pageReadCounter = 0;
      infoToReturn.pageSavesCounter = 0;
    } catch (int excep) {
      // ALREADY_EXISTS or other exceptions
    }
  }
  cout << "\nsrednia liczba operacji:\n"
       << "odczyty: " << (double)read / (nmbOfOperations)
       << "\nzapisy: " << (double)writes / (nmbOfOperations) << endl;
}
