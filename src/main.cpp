#include <algorithm>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <random>
#include <string>
#include <vector>

extern "C" {
#include "aes.h"
}

namespace fs = std::filesystem;

struct CryptoOptions {
    std::string input;
    std::string output;
    std::string password;
    bool decrypt = false;
    std::string passwordFile;
};

// PBKDF2-SHA256 の簡易実装（本格的な実装ではないが、基本的な鍵導出）
std::vector<uint8_t> derive_key(const std::string& password, const std::vector<uint8_t>& salt, size_t key_length = 32) {
    std::vector<uint8_t> key(key_length);
    std::string combined = password + std::string(salt.begin(), salt.end());

    // 簡易的な鍵導出（本番ではより強力な実装を使用）
    std::hash<std::string> hasher;
    size_t hash_value = hasher(combined);

    for (size_t i = 0; i < key_length; ++i) {
        key[i] = static_cast<uint8_t>((hash_value >> (i % 8) * 8) & 0xFF);
        hash_value = hasher(std::to_string(hash_value) + combined);
    }

    return key;
}

// PKCS7 パディング
std::vector<uint8_t> pad_data(const std::vector<uint8_t>& data, size_t block_size = 16) {
    size_t padding_length = block_size - (data.size() % block_size);
    std::vector<uint8_t> padded = data;
    padded.insert(padded.end(), padding_length, static_cast<uint8_t>(padding_length));
    return padded;
}

// PKCS7 アンパディング
std::vector<uint8_t> unpad_data(const std::vector<uint8_t>& data) {
    if (data.empty()) {
        throw std::runtime_error("Empty data cannot be unpadded");
    }

    uint8_t padding_length = data.back();
    if (padding_length == 0 || padding_length > 16) {
        throw std::runtime_error("Invalid padding");
    }

    // パディングの検証
    for (size_t i = data.size() - padding_length; i < data.size(); ++i) {
        if (data[i] != padding_length) {
            throw std::runtime_error("Invalid padding");
        }
    }

    return std::vector<uint8_t>(data.begin(), data.end() - padding_length);
}

// AES-256-ECB 暗号化
std::vector<uint8_t> aes_encrypt(const std::vector<uint8_t>& plaintext, const std::vector<uint8_t>& key) {
    std::vector<uint8_t> padded = pad_data(plaintext);
    std::vector<uint8_t> ciphertext(padded.size());

    struct AES_ctx ctx;
    AES_init_ctx(&ctx, key.data());

    for (size_t i = 0; i < padded.size(); i += 16) {
        std::vector<uint8_t> block(padded.begin() + i, padded.begin() + i + 16);
        AES_ECB_encrypt(&ctx, block.data());
        std::copy(block.begin(), block.end(), ciphertext.begin() + i);
    }

    return ciphertext;
}

// AES-256-ECB 復号化
std::vector<uint8_t> aes_decrypt(const std::vector<uint8_t>& ciphertext, const std::vector<uint8_t>& key) {
    std::vector<uint8_t> plaintext(ciphertext.size());

    struct AES_ctx ctx;
    AES_init_ctx(&ctx, key.data());

    for (size_t i = 0; i < ciphertext.size(); i += 16) {
        std::vector<uint8_t> block(ciphertext.begin() + i, ciphertext.begin() + i + 16);
        AES_ECB_decrypt(&ctx, block.data());
        std::copy(block.begin(), block.end(), plaintext.begin() + i);
    }

    return unpad_data(plaintext);
}

void encrypt_file(const fs::path& input_path, const fs::path& output_path, const std::string& password) {
    // ファイルを読み込み
    std::ifstream input_file(input_path, std::ios::binary);
    if (!input_file) {
        throw std::runtime_error("Cannot open input file: " + input_path.string());
    }

    std::vector<uint8_t> plaintext((std::istreambuf_iterator<char>(input_file)), std::istreambuf_iterator<char>());

    // ソルトを生成
    std::vector<uint8_t> salt(16);
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis(0, 255);

    for (auto& byte : salt) byte = dis(gen);

    // 鍵導出
    auto key = derive_key(password, salt);

    // 暗号化
    auto ciphertext = aes_encrypt(plaintext, key);

    // ヘッダー付きで保存: salt(16) + ciphertext
    std::ofstream output_file(output_path, std::ios::binary);
    if (!output_file) {
        throw std::runtime_error("Cannot open output file: " + output_path.string());
    }

    output_file.write(reinterpret_cast<const char*>(salt.data()), salt.size());
    output_file.write(reinterpret_cast<const char*>(ciphertext.data()), ciphertext.size());
}

void decrypt_file(const fs::path& input_path, const fs::path& output_path, const std::string& password) {
    // ファイルを読み込み
    std::ifstream input_file(input_path, std::ios::binary);
    if (!input_file) {
        throw std::runtime_error("Cannot open input file: " + input_path.string());
    }

    std::vector<uint8_t> data((std::istreambuf_iterator<char>(input_file)), std::istreambuf_iterator<char>());

    if (data.size() < 16) {  // salt(16) + ciphertext(1+)
        throw std::runtime_error("Invalid encrypted file format");
    }

    // ヘッダーを解析
    std::vector<uint8_t> salt(data.begin(), data.begin() + 16);
    std::vector<uint8_t> ciphertext(data.begin() + 16, data.end());

    // 鍵導出
    auto key = derive_key(password, salt);

    // 復号化
    auto plaintext = aes_decrypt(ciphertext, key);

    // 保存
    std::ofstream output_file(output_path, std::ios::binary);
    if (!output_file) {
        throw std::runtime_error("Cannot open output file: " + output_path.string());
    }

    output_file.write(reinterpret_cast<const char*>(plaintext.data()), plaintext.size());
}

void print_help(const std::string& program_name) {
    std::cout << "Usage: " << program_name << " <input-file> [options]\n";
    std::cout << "\n";
    std::cout << "Options:\n";
    std::cout << "  -o, --output FILE     Output file\n";
    std::cout << "  -p, --password PASS   Password\n";
    std::cout << "  --decrypt             Decrypt mode\n";
    std::cout << "  --password-file FILE  Password file\n";
    std::cout << "  -h, --help           Show this help\n";
}

bool parse_args(int argc, char* argv[], CryptoOptions& options) {
    if (argc < 2) {
        print_help(argv[0]);
        return false;
    }

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "-h" || arg == "--help") {
            print_help(argv[0]);
            return false;
        }
        if (arg == "-o" || arg == "--output") {
            if (i + 1 >= argc) {
                std::cerr << "Missing output file value.\n";
                return false;
            }
            options.output = argv[++i];
            continue;
        }
        if (arg == "-p" || arg == "--password") {
            if (i + 1 >= argc) {
                std::cerr << "Missing password value.\n";
                return false;
            }
            options.password = argv[++i];
            continue;
        }
        if (arg == "--decrypt") {
            options.decrypt = true;
            continue;
        }
        if (arg == "--password-file") {
            if (i + 1 >= argc) {
                std::cerr << "Missing password file value.\n";
                return false;
            }
            options.passwordFile = argv[++i];
            continue;
        }
        if (!arg.empty() && arg[0] == '-') {
            std::cerr << "Unknown option: " << arg << "\n";
            return false;
        }
        if (options.input.empty()) {
            options.input = arg;
        } else {
            std::cerr << "Multiple input files specified.\n";
            return false;
        }
    }

    if (options.input.empty()) {
        std::cerr << "Input file is required.\n";
        return false;
    }

    return true;
}

std::string get_password(const CryptoOptions& options) {
    if (!options.passwordFile.empty()) {
        std::ifstream file(options.passwordFile);
        if (!file) {
            throw std::runtime_error("Cannot open password file: " + options.passwordFile);
        }
        std::string password;
        std::getline(file, password);
        return password;
    } else if (!options.password.empty()) {
        return options.password;
    } else {
        std::cerr << "Password is required. Use -p or --password-file.\n";
        throw std::runtime_error("Password not provided");
    }
}

fs::path generate_output_path(const fs::path& input_path, bool decrypt) {
    if (decrypt) {
        if (input_path.extension() == ".enc") {
            return input_path.stem();
        } else {
            return input_path.string() + ".dec";
        }
    } else {
        return input_path.string() + ".enc";
    }
}

int main(int argc, char* argv[]) {
    CryptoOptions options;

    if (!parse_args(argc, argv, options)) {
        return 1;
    }

    try {
        std::string password = get_password(options);

        fs::path input_path = options.input;
        if (!fs::exists(input_path)) {
            std::cerr << "Input file does not exist: " << input_path << "\n";
            return 1;
        }

        fs::path output_path = options.output.empty() ?
            generate_output_path(input_path, options.decrypt) : fs::path(options.output);

        if (options.decrypt) {
            decrypt_file(input_path, output_path, password);
            std::cout << "Decryption completed: " << input_path << " -> " << output_path << "\n";
        } else {
            encrypt_file(input_path, output_path, password);
            std::cout << "Encryption completed: " << input_path << " -> " << output_path << "\n";
        }

    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }

    return 0;
}
