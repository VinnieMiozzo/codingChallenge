#include <fstream>
#include <iostream>
#include <string>
#include <algorithm>
#include <cctype>

int validOptions(const char* prog){
  std::cerr << "Usage:\n"
            << "  " << prog << " <filename>\n"
            << "  " << prog << " <-l | -w | -c | -m> [filename]\n";
  return 1;
}

bool isOptionValid(const std::string& option){
  if (option.length() != 2) return false;
  if (option[0] != '-') return false;
  char f = option[1];
  return (f == 'l' || f == 'w' || f == 'c' || f == 'm');
}

static void rewindFile(std::ifstream& file){
  file.clear();
  file.seekg(0, std::ios::beg);
}

// Streaming byte counter (works for both files and stdin)
long long countNumberOfBites(std::istream& in){
  long long numOfBytes = 0;
  char buf[8192];

  while (in){
    in.read(buf, sizeof(buf));
    numOfBytes += static_cast<long long>(in.gcount());
  }
  return numOfBytes;
}

long long countNumberOfLines(std::istream& in){
  long long numOfLines = 0;
  char buf[8192];

  while (in){
    in.read(buf, sizeof(buf));
    std::streamsize got = in.gcount();
    if (got <= 0) break;
    numOfLines += std::count(buf, buf + got, '\n');
  }

  return numOfLines;
}

long long countNumberOfWords(std::istream& in){
  long long numOfWords = 0;
  bool inWord = false;
  char buf[8192];

  while (in){
    in.read(buf, sizeof(buf));
    std::streamsize got = in.gcount();
    if (got <= 0) break;

    for (std::streamsize i = 0; i < got; ++i){
      unsigned char ch = static_cast<unsigned char>(buf[i]);
      if (std::isspace(ch)){
        inWord = false;
      } else if (!inWord){
        ++numOfWords;
        inWord = true;
      }
    }
  }
  return numOfWords;
}

// UTF-8 "character" count approximation (counts code points by counting non-continuation bytes)
long long countNumberOfCharsUtf8(std::istream& in){
  long long chars = 0;
  char buf[8192];

  while (in){
    in.read(buf, sizeof(buf));
    std::streamsize got = in.gcount();
    if (got <= 0) break;

    for (std::streamsize i = 0; i < got; ++i){
      unsigned char b = static_cast<unsigned char>(buf[i]);
      if ((b & 0xC0) != 0x80) ++chars;
    }
  }
  return chars;
}

int runOption(char option,
              std::istream& input,
              const std::string& filename,
              const char* progname){

  switch (option){
    case 'c':
      std::cout << countNumberOfBites(input) << " " << filename << "\n";
      return 0;

    case 'l':
      std::cout << countNumberOfLines(input) << " " << filename << "\n";
      return 0;

    case 'w':
      std::cout << countNumberOfWords(input) << " " << filename << "\n";
      return 0;

    case 'm':
      std::cout << countNumberOfCharsUtf8(input) << " " << filename << "\n";
      return 0;

    default:
      std::cout << "Invalid Option\n";
      return validOptions(progname);
  }
}

int main (int argc, char *argv[]){
  // 1) ./ccwc file.txt
  // 2) ./ccwc -w file.txt
  // 3) cat file.txt | ./ccwc -w
  if (argc != 2 && argc != 3){
    return validOptions(argv[0]);
  }

  // argc == 2 can be either: option (stdin) OR filename (default counts)
  if (argc == 2){
    std::string a1 = argv[1];

    // Case: ./ccwc -w   (read stdin)
    if (isOptionValid(a1)){
      char option = a1[1];
      return runOption(option, std::cin, "-", argv[0]);
    }

    // Case: ./ccwc file.txt  (default: print c l w)
    std::ifstream inputfile(argv[1], std::ios::binary);
    if (!inputfile.is_open()){
      std::cerr << "Error: Could not open file " << argv[1] << "\n";
      return 1;
    }

    long long bytes = countNumberOfBites(inputfile);
    rewindFile(inputfile);

    long long lines = countNumberOfLines(inputfile);
    rewindFile(inputfile);

    long long words = countNumberOfWords(inputfile);

    std::cout << bytes << " " << lines << " " << words << " " << argv[1] << "\n";
    return 0;
  }

  // argc == 3: ./ccwc -w file.txt
  if (!isOptionValid(std::string(argv[1]))){
    return validOptions(argv[0]);
  }

  char option = std::string(argv[1])[1];

  std::ifstream inputfile(argv[2], std::ios::binary);
  if (!inputfile.is_open()){
    std::cerr << "Error: Could not open file " << argv[2] << "\n";
    return 1;
  }

  return runOption(option, inputfile, argv[2], argv[0]);
}

