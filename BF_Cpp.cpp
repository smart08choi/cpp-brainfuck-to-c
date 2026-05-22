#include <fstream>
#include <string>
#include <iostream>
#include <iterator>
#include <filesystem>
#include <stdexcept>
#include <algorithm>

std::string read_file(const char* filename) {
	std::ifstream file(filename);
	std::string content((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
	return content;
}

std::string move_ptr(int count, int tab) {
	std::string indent(tab, ' ');
	if (count > 0) {
		if (count == 1) return indent + "++ptr;\n";
		return indent + "ptr += " + std::to_string(count) + ";\n";
	} else {
		if (count == -1) return indent + "--ptr;\n";
		return indent + "ptr -= " + std::to_string(-count) + ";\n";
	}
}

std::string change_value(int count, int tab) {
	std::string indent(tab, ' ');
	if (count > 0) {
		if (count == 1) return indent + "++*ptr;\n";
		return indent + "*ptr += " + std::to_string(count) + ";\n";
	} else {
		if (count == -1) return indent + "--*ptr;\n";
		return indent + "*ptr -= " + std::to_string(-count) + ";\n";
	}
}

std::string interpret(const std::string& code, const int MEMORY_SIZE) {
	std::string out_code = "#include <stdio.h>\n#include <stdlib.h>\n\nint main() {\n    unsigned char* base_ptr = (unsigned char*)calloc(" + std::to_string(MEMORY_SIZE) + ", sizeof(char));\n    if (!base_ptr) {\n        puts(\"Error: Unable to allocate memory.\");\n        return 1;\n    }\n    unsigned char* ptr = base_ptr;\n";
	char character;
	int len = code.length();
	int tab = 4;
	
	if (std::count(code.begin(), code.end(), '[') != std::count(code.begin(), code.end(), ']')) {
		throw std::runtime_error("Mismatched brackets in Brainfuck code");
	}
	
	for (int i = 0; i < len; i++) {
		character = code[i];
		
		if (std::string("><+-.,[]").find(character) == std::string::npos) continue;
		
		if (character == '[' && i + 2 < len && (code[i+1] == '-') && code[i+2] == ']') {
			out_code += std::string(tab, ' ') + "*ptr = 0;\n";
			i += 2;
			continue;
		}
		
		int count = 1;
		if (character == '>' || character == '<' || character == '+' || character == '-') {
			while (i + count < len && code[i + count] == character) {
				count++;
			}
		}
		
		switch (character) {
			case '>': {
				out_code += move_ptr(count, tab);
				i += count - 1;
				break;
			}
			case '<': {
				out_code += move_ptr(-count, tab);
				i += count - 1;
				break;
			}
			case '+': {
				out_code += change_value(count, tab);
				i += count - 1;
				break;
			}
			case '-': {
				out_code += change_value(-count, tab);
				i += count - 1;
				break;
			}
			case '.':
				out_code += std::string(tab, ' ') + "putchar(*ptr);\n";
				break;
			case ',':
				out_code += std::string(tab, ' ') + "*ptr = getchar();\n";
				break;
			case '[':
				out_code += std::string(tab, ' ') + "while (*ptr) {\n";
				tab += 4;
				break;
			case ']':
				tab -= 4;
				if (tab < 4) {
					throw std::runtime_error("Unexpected ']' found");
				}
				out_code += std::string(tab, ' ') + "}\n";
				break;
		}
	}
	tab = 0;
	out_code += "    free(base_ptr);\n    return 0;\n}\n";
	return out_code;
}

int main(int argc, char *argv[]) {
	if (argc != 2) {
		std::cout << "Usage: " << argv[0] << " <source_file>\n";
		return 1;
	}
	
	std::filesystem::path filePath(argv[1]);
	if (!filePath.has_extension()) {
		std::cerr << "The file does not have an extension.\n";
		return 1;
	}
	
	if (filePath.extension() != ".b" && filePath.extension() != ".bf") {
		std::cerr << "The file's extension should be \".b\" or \".bf\".\n";
		return 1;
	}
	
	std::string code = read_file(argv[1]);
	
	constexpr int MEMORY_SIZE = 32768;
	
	std::string interpreted_code;
	
	try {
		interpreted_code = interpret(code, MEMORY_SIZE);
	} catch (const std::exception& e) {
		std::cerr << "[Error] " << e.what() << "\n";
		return 1;
	}
	std::filesystem::path outputPath = filePath;
	outputPath.replace_extension(".c");
	
	std::ofstream OutFile(outputPath);
	
	if (OutFile.is_open()) {
		OutFile << interpreted_code << "\n";
		OutFile.close();
		std::cout << "File compiled successfully.\n";
	} else {
		std::cerr << "Unable to open file.\n";
		return 1;
	}
	
	return 0;
	
}
