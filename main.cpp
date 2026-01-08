#include "B_Tree.hpp"

#include <iostream>
#include <string>

#define TREE_FILE "data/tree1"
#define DATA_FILE "data/data1"

int main(int argc, char* argv[]) {
  using namespace std;
  B_Tree tree(TREE_FILE, DATA_FILE);


ifstream file;

    if(argc>1)
    {
        string filename = argv[1];
        file.open(filename);
        if (!file.is_open())
        {
            cerr<<"nie udalo sie otworzyc pliku:" << filename <<"\n";
            return 1;
        }

    }

  bool doing = true;
  while (doing) {
    TreeReturn resp;
    if (argc > 1 && !file.eof() && !file.fail())
        resp = tree.processCommand(file);
    else
    resp = tree.processCommand(cin);
    doing = resp.doContinue;
  }

  if (argc>1)
    file.close();

  return 0;
}
