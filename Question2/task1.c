// blockchain_full.c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <openssl/sha.h>

#define MAX_TRANSACTIONS 5
#define DATA_SIZE 256
#define HASH_SIZE 65  // 64 hex characters + null terminator

/* =========================
   TASK 1: Define Block Structure
   ========================= */
typedef struct Block {
    int index;
    char timestamp[30];
    char transactions[MAX_TRANSACTIONS][DATA_SIZE]; // Task 3: transactions
    int transactionCount;
    char previousHash[HASH_SIZE];
    char hash[HASH_SIZE];
    struct Block *next;  // Task 2: linked list
} Block;

/* --- Utility: Compute SHA-256 hash --- */
void computeHash(char *input, char *output) {
    unsigned char hash[SHA256_DIGEST_LENGTH];
    SHA256((unsigned char *)input, strlen(input), hash);

    for (int i = 0; i < SHA256_DIGEST_LENGTH; i++) {
        sprintf(output + (i * 2), "%02x", hash[i]);
    }
    output[HASH_SIZE - 1] = '\0';
}

/* --- Create a block --- */
Block* createBlock(int index, char transactions[MAX_TRANSACTIONS][DATA_SIZE], int transactionCount, const char *previousHash) {
    Block *newBlock = (Block*)malloc(sizeof(Block));
    newBlock->index = index;
    newBlock->transactionCount = transactionCount;

    // Timestamp
    time_t now = time(NULL);
    strftime(newBlock->timestamp, sizeof(newBlock->timestamp), "%Y-%m-%d %H:%M:%S", localtime(&now));

    // Copy transactions
    for (int i = 0; i < transactionCount; i++) {
        strcpy(newBlock->transactions[i], transactions[i]);
    }

    strcpy(newBlock->previousHash, previousHash);

    // Prepare string for hashing
    char input[DATA_SIZE * MAX_TRANSACTIONS + HASH_SIZE + 100];
    snprintf(input, sizeof(input), "%d%s%s", newBlock->index, newBlock->timestamp, newBlock->previousHash);

    for (int i = 0; i < transactionCount; i++) {
        strcat(input, newBlock->transactions[i]);
    }

    computeHash(input, newBlock->hash);

    newBlock->next = NULL;
    return newBlock;
}

/* --- Display a block --- */
void displayBlock(Block *block) {
    printf("\n--- Block %d ---\n", block->index);
    printf("Timestamp: %s\n", block->timestamp);
    printf("Transactions:\n");
    for (int i = 0; i < block->transactionCount; i++) {
        printf("   - %s\n", block->transactions[i]);
    }
    printf("Previous Hash: %s\n", block->previousHash);
    printf("Hash: %s\n", block->hash);
}

/* =========================
   TASK 2: Blockchain as Linked List
   ========================= */
typedef struct Blockchain {
    Block *head;
    Block *tail;
    int size;
} Blockchain;

/* --- Initialize blockchain --- */
Blockchain* createBlockchain() {
    Blockchain *chain = (Blockchain*)malloc(sizeof(Blockchain));
    chain->head = chain->tail = NULL;
    chain->size = 0;
    return chain;
}

/* --- Add block to blockchain --- */
void addBlock(Blockchain *chain, char transactions[MAX_TRANSACTIONS][DATA_SIZE], int transactionCount) {
    if (chain->size == 0) {
        // Genesis block
        Block *genesis = createBlock(0, transactions, transactionCount, "0");
        chain->head = chain->tail = genesis;
    } else {
        Block *newBlock = createBlock(chain->size, transactions, transactionCount, chain->tail->hash);
        chain->tail->next = newBlock;
        chain->tail = newBlock;
    }
    chain->size++;
}

/* --- Validate blockchain integrity --- */
int validateBlockchain(Blockchain *chain) {
    Block *current = chain->head;
    while (current != NULL && current->next != NULL) {
        if (strcmp(current->hash, current->next->previousHash) != 0) {
            return 0; // Invalid chain
        }
        current = current->next;
    }
    return 1;
}

/* =========================
   TASK 3: Simulating Transactions
   ========================= */
// Transactions are already included in block structure.
// We just need to build an array of transaction strings before adding a block.

/* =========================
   TASK 4: Blockchain Persistence
   ========================= */
void saveBlockchain(Blockchain *chain, const char *filename) {
    FILE *file = fopen(filename, "w");
    if (!file) {
        perror("Error opening file for writing");
        return;
    }

    Block *current = chain->head;
    while (current != NULL) {
        fprintf(file, "%d|%s|%d|", current->index, current->timestamp, current->transactionCount);
        for (int i = 0; i < current->transactionCount; i++) {
            fprintf(file, "%s;", current->transactions[i]);
        }
        fprintf(file, "|%s|%s\n", current->previousHash, current->hash);
        current = current->next;
    }

    fclose(file);
}

Blockchain* loadBlockchain(const char *filename) {
    FILE *file = fopen(filename, "r");
    if (!file) {
        perror("Error opening file for reading");
        return NULL;
    }

    Blockchain *chain = createBlockchain();
    char line[1024];

    while (fgets(line, sizeof(line), file)) {
        int index, transactionCount;
        char timestamp[30], transactions[MAX_TRANSACTIONS][DATA_SIZE];
        char previousHash[HASH_SIZE], hash[HASH_SIZE];

        sscanf(line, "%d|%29[^|]|%d|", &index, timestamp, &transactionCount);

        // Extract transactions
        char *ptr = strchr(line, '|');
        ptr = strchr(ptr + 1, '|');
        ptr = strchr(ptr + 1, '|');
        char *txStart = ptr + 1;
        char *txEnd = strchr(txStart, '|');
        *txEnd = '\0';

        char *token = strtok(txStart, ";");
        int i = 0;
        while (token != NULL && i < transactionCount) {
            strcpy(transactions[i++], token);
            token = strtok(NULL, ";");
        }

        sscanf(txEnd + 1, "%64[^|]|%64s", previousHash, hash);

        // Create block
        Block *block = createBlock(index, transactions, transactionCount, previousHash);
        strcpy(block->hash, hash); // Keep stored hash
        if (chain->size == 0) {
            chain->head = chain->tail = block;
        } else {
            chain->tail->next = block;
            chain->tail = block;
        }
        chain->size++;
    }

    fclose(file);
    return chain;
}

/* =========================
   MAIN FUNCTION (Test all tasks)
   ========================= */
int main() {
    Blockchain *chain = createBlockchain();

    // Block 0 (Genesis)
    char tx1[MAX_TRANSACTIONS][DATA_SIZE] = {"Alice pays Bob 10 BTC"};
    addBlock(chain, tx1, 1);

    // Block 1
    char tx2[MAX_TRANSACTIONS][DATA_SIZE] = {"Bob pays Charlie 5 BTC", "Charlie pays Dave 2 BTC"};
    addBlock(chain, tx2, 2);

    // Block 2
    char tx3[MAX_TRANSACTIONS][DATA_SIZE] = {"Dave pays Alice 1 BTC"};
    addBlock(chain, tx3, 1);

    // Display blockchain
    Block *current = chain->head;
    while (current != NULL) {
        displayBlock(current);
        current = current->next;
    }

    // Validate blockchain
    printf("\nBlockchain valid? %s\n", validateBlockchain(chain) ? "YES" : "NO");

    // Save blockchain to file
    saveBlockchain(chain, "blockchain_data.txt");

    // Load blockchain from file
    Blockchain *loadedChain = loadBlockchain("blockchain_data.txt");
    printf("\n--- Loaded Blockchain from File ---\n");
    current = loadedChain->head;
    while (current != NULL) {
        displayBlock(current);
        current = current->next;
    }

    return 0;
}
