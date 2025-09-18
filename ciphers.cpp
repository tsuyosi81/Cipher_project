#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "include/caesar_dec.h"
#include "include/caesar_enc.h"
#include "include/subst_dec.h"
#include "include/subst_enc.h"
#include "utils.h"

using namespace std;

// Initialize random number generator in .cpp file for ODR reasons
std::mt19937 Random::rng;

const string ALPHABET = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";

// Function declarations go at the top of the file so we can call them
// anywhere in our program, such as in main or in other functions.
// Most other function declarations are in the included header
// files.

pair<vector<string>, vector<int>> loadQuadgrams(const string& filename) {
  vector<string> quadgrams;
  vector<int> counts;
  ifstream file(filename);
  string line;
  while (getline(file, line)) {
    size_t comma = line.find(',');
    if (comma != string::npos) {
      string quad = line.substr(0, comma);
      int count = stoi(line.substr(comma + 1));
      quadgrams.push_back(quad);
      counts.push_back(count);
    }
  }
  return {quadgrams, counts};
}

// When you add a new helper function, make sure to declare it up here!
vector<string> loadDictionary(const string& filename) {
  vector<string> dict;
  ifstream file(filename);
  string word;
  while (file >> word) {
    // clean + uppercase
    string cleaned = clean(word);
    if (!cleaned.empty()) {
      dict.push_back(cleaned);
    }
  }
  return dict;
}

void decryptSubstCipherFileCommand(const QuadgramScorer& scorer);

/**
 * Print instructions for using the program.
 */
void printMenu();

int main() {
  Random::seed(time(NULL));
  string command;

  // Load dictionary once
  vector<string> dictionary = loadDictionary("dictionary.txt");

  // Load quadgrams once
  auto [quadgrams, counts] = loadQuadgrams("english_quadgrams.txt");
  QuadgramScorer scorer(quadgrams, counts);

  cout << "Welcome to Ciphers!" << endl;
  cout << "-------------------" << endl;
  cout << endl;

  do {
    printMenu();
    cout << endl << "Enter a command (case does not matter): ";

    getline(cin, command);
    cout << endl;

    if (command == "R" || command == "r") {
      string seed_str;
      cout << "Enter a non-negative integer to seed the random number "
              "generator: ";
      getline(cin, seed_str);
      Random::seed(stoi(seed_str));
    } else if (command == "C" || command == "c") {
      caesarEncryptCommand();
    } else if (command == "D" || command == "d") {
      caesarDecryptCommand(dictionary);  // <-- fixed
    } else if (command == "A" || command == "a") {
      applyRandSubstCipherCommand();
    } else if (command == "E" || command == "e") {
      computeEnglishnessCommand(scorer);
    } else if (command == "S" || command == "s") {
      decryptSubstCipherCommand(scorer);
    } else if (command == "F" || command == "f") {
      decryptSubstCipherFileCommand(scorer);
    }

    cout << endl;

  } while (!(command == "x" || command == "X") && !cin.eof());

  return 0;
}

void printMenu() {
  cout << "Ciphers Menu" << endl;
  cout << "------------" << endl;
  cout << "C - Encrypt with Caesar Cipher" << endl;
  cout << "D - Decrypt Caesar Cipher" << endl;
  cout << "E - Compute English-ness Score" << endl;
  cout << "A - Apply Random Substitution Cipher" << endl;
  cout << "S - Decrypt Substitution Cipher from Console" << endl;
  cout << "F - Decrypt Substitution Cipher from File" << endl;
  cout << "R - Set Random Seed for Testing" << endl;
  cout << "X - Exit Program" << endl;
}

// "#pragma region" and "#pragma endregion" group related functions in this file
// to tell VSCode that these are "foldable". You might have noticed the little
// down arrow next to functions or loops, and that you can click it to collapse
// those bodies. This lets us do the same thing for arbitrary chunks!
#pragma region CaesarEnc

char rot(char c, int amount) {
  // Step 1: Find the index of c in the ALPHABET string (0..25).
  int idx = ALPHABET.find(c);

  // Step 2: Add the rotation amount, wrap around with % 26.
  int newIdx = (idx + amount) % 26;
  if (newIdx < 0) {
    newIdx += 26;  // handle negative shifts
  }

  // Step 3: Return the character at the new index.
  return ALPHABET[newIdx];
}

string rot(const string& line, int amount) {
  string result;

  for (char c : line) {
    if (isalpha(c)) {
      // 1.1 Convert to uppercase
      c = toupper(c);

      // Rotate using the char rot() function we wrote earlier
      result += rot(c, amount);
    } else if (isspace(c)) {
      // 1.2 Keep spaces unchanged
      result += c;
    }
    // If it's punctuation or something else, it'll skip it
  }

  return result;
}

void caesarEncryptCommand() {
  string line;
  string amount_str;
  int amount;

  // Ask user for message to encrypt
  cout << "Enter the text to encrypt:";
  getline(cin, line);

  // Ask user for rotation amount
  cout << "Enter the number of characters to rotate by:";
  getline(cin, amount_str);

  // Convert input string to integer
  amount = stoi(amount_str);

  // Encrypt the message
  string encrypted = rot(line, amount);

  // Print the result
  cout << encrypted << endl;
}

#pragma endregion CaesarEnc

#pragma region CaesarDec

void rot(vector<string>& strings, int amount) {
  for (string& s : strings) {
    s = rot(s, amount);
  }
}

string clean(const string& s) {
  string result;
  for (char c : s) {
    if (isalpha(c)) {
      result += toupper(c);
    }
  }
  return result;
}

vector<string> splitBySpaces(const string& s) {
  vector<string> words;
  istringstream iss(s);
  string word;
  while (iss >> word) {            // skips extra spaces automatically
    words.push_back(clean(word));  // make sure cleaned + uppercase
  }
  return words;
}

string joinWithSpaces(const vector<string>& words) {
  string result;
  for (size_t i = 0; i < words.size(); i++) {
    result += words[i];
    if (i + 1 < words.size()) {
      result += " ";
    }
  }
  return result;
}

int numWordsIn(const vector<string>& words, const vector<string>& dict) {
  int count = 0;
  for (const string& w : words) {
    if (find(dict.begin(), dict.end(), w) != dict.end()) {
      count++;
    }
  }
  return count;
}

void caesarDecryptCommand(const vector<string>& dict) {
  string line;
  cout << "Enter the text to decrypt:";
  getline(cin, line);

  vector<tuple<int, int, string>> candidates;

  for (int shift = 0; shift < 26; shift++) {
    vector<string> words = splitBySpaces(line);
    rot(words, shift);

    int score = numWordsIn(words, dict);

    bool accept = false;
    if (words.size() == 1) {
      // only accept if the word itself is in dictionary
      if (find(dict.begin(), dict.end(), words[0]) != dict.end()) {
        accept = true;
      }
    } else if (words.size() >= 2) {
      // multi-word requires at least 2 words in dict
      accept = (score >= 2);
    }

    if (accept) {
      candidates.push_back({score, shift, joinWithSpaces(words)});
    }
  }

  if (!candidates.empty()) {
    // sort: highest score first, then smaller shift
    sort(candidates.begin(), candidates.end(), [](auto& a, auto& b) {
      if (get<0>(a) != get<0>(b)) return get<0>(a) > get<0>(b);
      return get<1>(a) < get<1>(b);
    });

    for (auto& c : candidates) {
      cout << get<2>(c) << endl;
    }
  } else {
    cout << "No good decryptions found" << endl;
  }
}

#pragma endregion CaesarDec

#pragma region SubstEnc

string applySubstCipher(const vector<char>& cipher, const string& s) {
  string result;
  for (char c : s) {
    if (isalpha(c)) {
      char upper = toupper(c);
      int idx = upper - 'A';
      char mapped = cipher[idx];
      result += mapped;  // always uppercase
    } else {
      result += c;  // keep spaces/punctuation
    }
  }
  return result;
}

void applyRandSubstCipherCommand() {
  string line;
  cout << "Enter the text to encrypt: ";
  getline(cin, line);

  // Generate a random substitution cipher
  vector<char> cipher = genRandomSubstCipher();

  // Encrypt
  string encrypted = applySubstCipher(cipher, line);

  // Print result
  cout << encrypted << endl;
}

#pragma endregion SubstEnc

#pragma region SubstDec

double scoreString(const QuadgramScorer& scorer, const string& s) {
  double total = 0.0;
  if (s.size() < 4) return total;

  for (size_t i = 0; i + 3 < s.size(); i++) {
    string quad = s.substr(i, 4);
    total += scorer.getScore(quad);
  }
  return total;
}

void computeEnglishnessCommand(const QuadgramScorer& scorer) {
  string line;
  cout << "Enter a string for scoring:";

  getline(cin, line);

  // Clean: keep only A–Z, uppercase
  string cleaned;
  for (char c : line) {
    if (isalpha(c)) cleaned += toupper(c);
  }

  if (cleaned.size() < 4) {
    cout << "Text too short to score" << endl;
    return;
  }

  double score = scoreString(scorer, cleaned);
  cout << "Score: " << score << endl;
}

vector<char> hillClimb(const QuadgramScorer& scorer, const string& ciphertext) {
  vector<char> key = genRandomSubstCipher();

  string bestDecryption = applySubstCipher(key, ciphertext);
  double bestScore = scoreString(scorer, clean(bestDecryption));

  int trialsWithoutImprovement = 0;

  while (trialsWithoutImprovement < 1000) {
    vector<char> newKey = key;

    // pick two random indices to swap
    int i = Random::randInt(25);
    int j = Random::randInt(25);
    while (i == j) {
      j = Random::randInt(25);
    }
    swap(newKey[i], newKey[j]);

    string candidate = applySubstCipher(newKey, ciphertext);
    double candidateScore = scoreString(scorer, clean(candidate));

    if (candidateScore > bestScore) {
      key = newKey;
      bestDecryption = candidate;
      bestScore = candidateScore;
      trialsWithoutImprovement = 0;
    } else {
      trialsWithoutImprovement++;
    }
  }

  return key;
}

vector<char> decryptSubstCipher(const QuadgramScorer& scorer,
                                const string& ciphertext) {
  double bestScore = -1e9;
  vector<char> bestKey;

  for (int i = 0; i < 25; i++) {
    vector<char> candidateKey = hillClimb(scorer, ciphertext);
    string candidateDecryption = applySubstCipher(candidateKey, ciphertext);
    double candidateScore = scoreString(scorer, clean(candidateDecryption));

    if (candidateScore > bestScore) {
      bestScore = candidateScore;
      bestKey = candidateKey;
    }
  }

  return bestKey;
}

void decryptSubstCipherCommand(const QuadgramScorer& scorer) {
  string line;
  cout << "Enter text to decrypt: ";
  getline(cin, line);

  // Uppercase letters, keep spaces/punctuation
  for (char& c : line) {
    if (islower(c)) c = toupper(c);
  }

  vector<char> bestKey = decryptSubstCipher(scorer, line);
  string decrypted = applySubstCipher(bestKey, line);

  cout << decrypted << endl;
}

#pragma endregion SubstDec

void decryptSubstCipherFileCommand(const QuadgramScorer& scorer) {
  string inputFilename, outputFilename;

  cout << "Enter input filename: ";
  getline(cin, inputFilename);

  cout << "Enter output filename: ";
  getline(cin, outputFilename);

  // Read input file
  ifstream inFile(inputFilename);
  if (!inFile) {
    cerr << "Error: Could not open input file." << endl;
    return;
  }
  stringstream buffer;
  buffer << inFile.rdbuf();
  string ciphertext = buffer.str();
  inFile.close();

  // Convert to uppercase (keep non-letters)
  for (char& c : ciphertext) {
    if (islower(c)) c = toupper(c);
  }

  // Decrypt
  vector<char> bestKey = decryptSubstCipher(scorer, ciphertext);
  string decrypted = applySubstCipher(bestKey, ciphertext);

  // Write to output file
  ofstream outFile(outputFilename);
  if (!outFile) {
    cerr << "Error: Could not open output file." << endl;
    return;
  }
  outFile << decrypted;
  outFile.close();

  cout << "Decryption complete. Output written to " << outputFilename << endl;
}
