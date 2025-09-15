#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <openssl/sha.h>  // For SHA-256 hashing

// Block structure
typedef struct Block {
    int index;                      // Position in blockchain
    char timestamp[30];             // Time block was created
    char data[256];                 // Transaction or message
    char prev_hash[65];             // Hash of previous block
    char hash[65];                  // Current block hash
    struct Block *next;             // Pointer to next block
} Block;

// Function to compute SHA-256 hash
void calculate_hash(char *output, char *input) {
    unsigned char hash[SHA256_DIGEST_LENGTH];
    SHA256((unsigned char*)input, strlen(input), hash);

    for (int i = 0; i < SHA256_DIGEST_LENGTH; i++) {
        sprintf(output + (i * 2), "%02x", hash[i]);
    }
    output[64] = '\0';
}

// Create a new block
Block* create_block(int index, char *data, char *prev_hash) {
    Block *new_block = (Block*)malloc(sizeof(Block));
    new_block->index = index;

    // Timestamp
    time_t now = time(NULL);
    strftime(new_block->timestamp, sizeof(new_block->timestamp), "%Y-%m-%d %H:%M:%S", localtime(&now));

    strcpy(new_block->data, data);
    strcpy(new_block->prev_hash, prev_hash);

    // Combine block content for hashing
    char input[1024];
    snprintf(input, sizeof(input), "%d%s%s%s", index, new_block->timestamp, data, prev_hash);

    calculate_hash(new_block->hash, input);

    new_block->next = NULL;
    return new_block;
}

// Add block to blockchain
void add_block(Block **chain, char *data) {
    Block *temp = *chain;

    if (temp == NULL) {
        // Genesis block
        *chain = create_block(0, data, "0");
    } else {
        // Traverse to last block
        while (temp->next != NULL) temp = temp->next;

        Block *new_block = create_block(temp->index + 1, data, temp->hash);
        temp->next = new_block;
    }
}

// Validate blockchain integrity
int validate_chain(Block *chain) {
    Block *current = chain;

    while (current != NULL && current->next != NULL) {
        char recalculated_hash[65];
        char input[1024];

        snprintf(input, sizeof(input), "%d%s%s%s", 
                 current->index, current->timestamp, 
                 current->data, current->prev_hash);

        calculate_hash(recalculated_hash, input);

        // Compare stored hash with recalculated
        if (strcmp(current->hash, recalculated_hash) != 0) {
            return 0; // Tampered
        }

        // Check if next block's prev_hash matches current hash
        if (strcmp(current->hash, current->next->prev_hash) != 0) {
            return 0; // Chain broken
        }

        current = current->next;
    }

    return 1; // Valid blockchain
}

// Print blockchain
void print_chain(Block *chain) {
    Block *temp = chain;
    while (temp != NULL) {
        printf("\n--- Block %d ---\n", temp->index);
        printf("Timestamp: %s\n", temp->timestamp);
        printf("Data: %s\n", temp->data);
        printf("Prev Hash: %s\n", temp->prev_hash);
        printf("Hash: %s\n", temp->hash);
        temp = temp->next;
    }
}

int main() {
    Block *blockchain = NULL;

    add_block(&blockchain, "Genesis Block");
    add_block(&blockchain, "Transaction A -> B");
    add_block(&blockchain, "Transaction C -> D");

    print_chain(blockchain);

    if (validate_chain(blockchain)) {
        printf("\nBlockchain is VALID ✅\n");
    } else {
        printf("\nBlockchain is INVALID ❌\n");
    }

    return 0;
}
