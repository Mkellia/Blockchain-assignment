#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <openssl/sha.h>  // SHA-256

// ---------------- Transaction Structure ----------------
typedef struct {
    char sender[50];
    char receiver[50];
    double amount;
} Transaction;

// ---------------- Block Structure ----------------
typedef struct Block {
    int index;
    char timestamp[30];
    char prev_hash[65];
    char hash[65];

    Transaction transactions[5];   // List of transactions (max 5 per block)
    int tx_count;

    struct Block *next;
} Block;

// ---------------- Hashing Function ----------------
void calculate_hash(char *output, char *input) {
    unsigned char hash[SHA256_DIGEST_LENGTH];
    SHA256((unsigned char*)input, strlen(input), hash);

    for (int i = 0; i < SHA256_DIGEST_LENGTH; i++) {
        sprintf(output + (i * 2), "%02x", hash[i]);
    }
    output[64] = '\0';
}

// ---------------- Create a New Block ----------------
Block* create_block(int index, char *prev_hash) {
    Block *new_block = (Block*)malloc(sizeof(Block));
    new_block->index = index;
    new_block->tx_count = 0;

    time_t now = time(NULL);
    strftime(new_block->timestamp, sizeof(new_block->timestamp),
             "%Y-%m-%d %H:%M:%S", localtime(&now));

    strcpy(new_block->prev_hash, prev_hash);
    strcpy(new_block->hash, "");
    new_block->next = NULL;

    return new_block;
}

// ---------------- Add Transaction ----------------
void add_transaction(Block *block, char *sender, char *receiver, double amount) {
    if (block->tx_count < 5) {
        strcpy(block->transactions[block->tx_count].sender, sender);
        strcpy(block->transactions[block->tx_count].receiver, receiver);
        block->transactions[block->tx_count].amount = amount;
        block->tx_count++;
    } else {
        printf("Block %d is full! Cannot add more transactions.\n", block->index);
    }
}

// ---------------- Finalize Block (Compute Hash) ----------------
void finalize_block(Block *block) {
    char input[2048] = "";
    sprintf(input, "%d%s%s", block->index, block->timestamp, block->prev_hash);

    for (int i = 0; i < block->tx_count; i++) {
        char tx[200];
        sprintf(tx, "%s->%s:%.2f", 
                block->transactions[i].sender,
                block->transactions[i].receiver,
                block->transactions[i].amount);
        strcat(input, tx);
    }

    calculate_hash(block->hash, input);
}

// ---------------- Add Block to Chain ----------------
void add_block(Block **chain, Block *new_block) {
    if (*chain == NULL) {
        *chain = new_block;  // Genesis block
    } else {
        Block *temp = *chain;
        while (temp->next != NULL) temp = temp->next;
        temp->next = new_block;
    }
}

// ---------------- Validate Blockchain ----------------
int validate_chain(Block *chain) {
    Block *current = chain;
    while (current != NULL && current->next != NULL) {
        char recalculated[65];
        char input[2048] = "";
        sprintf(input, "%d%s%s", current->index, current->timestamp, current->prev_hash);

        for (int i = 0; i < current->tx_count; i++) {
            char tx[200];
            sprintf(tx, "%s->%s:%.2f", 
                    current->transactions[i].sender,
                    current->transactions[i].receiver,
                    current->transactions[i].amount);
            strcat(input, tx);
        }

        calculate_hash(recalculated, input);

        if (strcmp(current->hash, recalculated) != 0) return 0;
        if (strcmp(current->hash, current->next->prev_hash) != 0) return 0;

        current = current->next;
    }
    return 1;
}

// ---------------- Print Blockchain ----------------
void print_chain(Block *chain) {
    Block *temp = chain;
    while (temp != NULL) {
        printf("\n--- Block %d ---\n", temp->index);
        printf("Timestamp: %s\n", temp->timestamp);
        printf("Prev Hash: %s\n", temp->prev_hash);
        printf("Hash: %s\n", temp->hash);
        printf("Transactions:\n");
        for (int i = 0; i < temp->tx_count; i++) {
            printf("  %s -> %s : %.2f BTC\n",
                   temp->transactions[i].sender,
                   temp->transactions[i].receiver,
                   temp->transactions[i].amount);
        }
        temp = temp->next;
    }
}

// ---------------- Main ----------------
int main() {
    Block *blockchain = NULL;

    // Genesis block
    Block *genesis = create_block(0, "0");
    add_transaction(genesis, "Alice", "Bob", 5.0);
    add_transaction(genesis, "Charlie", "Dave", 2.5);
    finalize_block(genesis);
    add_block(&blockchain, genesis);

    // Second block
    Block *block2 = create_block(1, genesis->hash);
    add_transaction(block2, "Bob", "Eve", 1.0);
    add_transaction(block2, "Dave", "Alice", 3.0);
    finalize_block(block2);
    add_block(&blockchain, block2);

    // Print chain
    print_chain(blockchain);

    // Validate
    if (validate_chain(blockchain)) {
        printf("\nBlockchain is VALID ✅\n");
    } else {
        printf("\nBlockchain is INVALID ❌\n");
    }

    return 0;
}
