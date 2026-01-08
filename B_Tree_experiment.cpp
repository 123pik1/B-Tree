#include "B_Tree.hpp"
#include "Number.hpp"
#include <cstdlib>
#include <ctime>
#include <iostream>
#include <vector>

using namespace std;

void B_Tree::experiment1() {
  srand(time(0));
  int nmbOfOperations = 10000;
  unsigned int read = 0;
  unsigned int writes = 0;
  vector<unsigned int> inserted_keys;

  // Phase 1: Insert random keys
  cout << "--- Performing " << nmbOfOperations << " random insertions ---"
       << endl;
  for (int i = 0; i < nmbOfOperations; i++) {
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

  cout << "\n -- mid tree --:\n";
  // printTree();

  // Phase 2: Delete random keys from the inserted ones
  cout << "--- Performing " << nmbOfOperations / 10 << " random deletions ---"
       << endl;
  for (int i = 0; i < nmbOfOperations / 10; i++) {
    if (inserted_keys.empty())
      break;

    int index_to_delete = rand() % inserted_keys.size();
    unsigned int key_to_delete = inserted_keys[index_to_delete];

    try {
      deleteFromTree(key_to_delete);
      inserted_keys.erase(inserted_keys.begin() + index_to_delete);
      read += infoToReturn.pageReadCounter;
      writes += infoToReturn.pageSavesCounter;
      infoToReturn.pageReadCounter = 0;
      infoToReturn.pageSavesCounter = 0;
    } catch (int excep) {
      // NOT_FOUND or other exceptions
    }
  }

  cout << "\n--- Final Tree State ---" << endl;
  printTree();

  cout << "\nsrednia liczba operacji:\n"
       << "odczyty: " << (double)read / (nmbOfOperations / 10)
       << "\nzapisy: " << (double)writes / (nmbOfOperations / 10) << endl;

  return;
}
