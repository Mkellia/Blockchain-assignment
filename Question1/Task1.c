#include <stdio.h>
#include <string.h>
#include <openssl/evp.h>

// Function to compute SHA-256 using EVP API (OpenSSL 3.0+ safe)
void sha256(const char *string, unsigned char output[EVP_MAX_MD_SIZE], unsigned int *output_len) {
    EVP_MD_CTX *ctx = EVP_MD_CTX_new();                     // Create hashing context
    EVP_DigestInit_ex(ctx, EVP_sha256(), NULL);             // Initialize SHA-256
    EVP_DigestUpdate(ctx, string, strlen(string));          // Process input
    EVP_DigestFinal_ex(ctx, output, output_len);            // Finalize and get hash
    EVP_MD_CTX_free(ctx);                                   // Free memory
}

int main() {
    const char *input = "Blockchain Cryptography";
    unsigned char hash[EVP_MAX_MD_SIZE];
    unsigned int hash_len;

    sha256(input, hash, &hash_len);

    printf("Input: %s\n", input);
    printf("SHA-256 Hash: ");
    for (unsigned int i = 0; i < hash_len; i++) {
        printf("%02x", hash[i]);
    }
    printf("\n");

    return 0;
}
