#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <openssl/evp.h>

// Define Block structure
typedef struct Block {
    int index;
    char timestamp[30];
    char data[256];
    unsigned char previousHash[EVP_MAX_MD_SIZE];
    unsigned char hash[EVP_MAX_MD_SIZE];
    unsigned int hash_len;
    struct Block *next;
} Block;

// Compute SHA-256 using EVP API
void computeHash(Block *block, unsigned char output[EVP_MAX_MD_SIZE], unsigned int *output_len) {
    char input[1024];
    snprintf(input, sizeof(input), "%d%s%s", block->index, block->timestamp, block->data);

    EVP_MD_CTX *ctx = EVP_MD_CTX_new();                 // Create context
    EVP_DigestInit_ex(ctx, EVP_sha256(), NULL);         // Init SHA-256
    EVP_DigestUpdate(ctx, input, strlen(input));        // Add block content
    EVP_DigestUpdate(ctx, block->previousHash, EVP_MAX_MD_SIZE); // Add previous hash
    EVP_DigestFinal_ex(ctx, output, output_len);        // Finalize
    EVP_MD_CTX_free(ctx);                               // Free context
}

// Create a new block
Block* createBlock(int index, const char *data, unsigned char prevHash[EVP_MAX_MD_SIZE]) {
    Block *newBlock = (Block*)malloc(sizeof(Block));
    newBlock->index = index;

    // Timestamp
    time_t now = time(NULL);
    strftime(newBlock->timestamp, sizeof(newBlock->timestamp), "%Y-%m-%d %H:%M:%S", localtime(&now));

    strcpy(newBlock->data, data);
    memcpy(newBlock->previousHash, prevHash, EVP_MAX_MD_SIZE);

    // Compute hash
    computeHash(newBlock, newBlock->hash, &newBlock->hash_len);

    newBlock->next = NULL;
    return newBlock;
}

// Validate blockchain
int validateChain(Block *head) {
    Block *current = head;
    while (current->next != NULL) {
        unsigned char recalculatedHash[EVP_MAX_MD_SIZE];
        unsigned int recalc_len;

        computeHash(current, recalculatedHash, &recalc_len);

        if (memcmp(recalculatedHash, current->hash, recalc_len) != 0) {
            return 0; // Hash mismatch
        }

        if (memcmp(current->hash, current->next->previousHash, recalc_len) != 0) {
            return 0; // Chain broken
        }

        current = current->next;
    }
    return 1; // Chain is valid
}

// Print hash in hex
void printHash(unsigned char hash[EVP_MAX_MD_SIZE], unsigned int hash_len) {
    for (unsigned int i = 0; i < hash_len; i++) {
        printf("%02x", hash[i]);
    }
}

int main() {
    // Genesis block
    unsigned char genesisPrev[EVP_MAX_MD_SIZE] = {0};
    Block *genesis = createBlock(0, "Genesis Block", genesisPrev);

    // Second block
    Block *second = createBlock(1, "Transaction: Alice pays Bob 10 BTC", genesis->hash);
    genesis->next = second;

    // Third block
    Block *third = createBlock(2, "Transaction: Bob pays Charlie 5 BTC", second->hash);
    second->next = third;

    // Print blockchain
    Block *current = genesis;
    while (current != NULL) {
        printf("\nBlock %d\n", current->index);
        printf("Timestamp: %s\n", current->timestamp);
        printf("Data: %s\n", current->data);
        printf("Previous Hash: "); printHash(current->previousHash, current->hash_len); printf("\n");
        printf("Hash: "); printHash(current->hash, current->hash_len); printf("\n");
        current = current->next;
    }

    // Validate
    if (validateChain(genesis))
        printf("\nBlockchain is VALID ✅\n");
    else
        printf("\nBlockchain is INVALID ❌\n");

    return 0;
}
