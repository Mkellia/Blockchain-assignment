#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <openssl/sha.h>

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

    Transaction transactions[5];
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
    }
}

// ---------------- Finalize Block ----------------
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

// ---------------- Add Block to Blockchain ----------------
void add_block(Block **chain, Block *new_block) {
    if (*chain == NULL) {
        *chain = new_block; // Genesis block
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

// ---------------- Save Blockchain to File ----------------
void save_blockchain(Block *chain, const char *filename) {
    FILE *fp = fopen(filename, "wb");
    if (!fp) {
        perror("Error opening file for writing");
        return;
    }

    Block *current = chain;
    while (current != NULL) {
        fwrite(current, sizeof(Block) - sizeof(Block*), 1, fp);
        current = current->next;
    }
    fclose(fp);
    printf("Blockchain saved to %s\n", filename);
}

// ---------------- Load Blockchain from File ----------------
Block* load_blockchain(const char *filename) {
    FILE *fp = fopen(filename, "rb");
    if (!fp) {
        perror("Error opening file for reading");
        return NULL;
    }

    Block *chain = NULL, *last = NULL;
    Block temp;

    while (fread(&temp, sizeof(Block) - sizeof(Block*), 1, fp)) {
        Block *new_block = (Block*)malloc(sizeof(Block));
        memcpy(new_block, &temp, sizeof(Block) - sizeof(Block*));
        new_block->next = NULL;

        if (chain == NULL) {
            chain = new_block;
        } else {
            last->next = new_block;
        }
        last = new_block;
    }

    fclose(fp);
    printf("Blockchain loaded from %s\n", filename);
    return chain;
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

    // Genesis block with custom names
    Block *genesis = create_block(0, "0");
    add_transaction(genesis, "Kellia", "Saiba", 5.0);
    add_transaction(genesis, "Kenny", "Colette", 2.5);
    finalize_block(genesis);
    add_block(&blockchain, genesis);

    // Second block
    Block *block2 = create_block(1, genesis->hash);
    add_transaction(block2, "Aubin", "Aaron", 1.0);
    add_transaction(block2, "Colette", "Kellia", 3.0);
    add_transaction(block2, "Saiba", "Kenny", 4.5);
    finalize_block(block2);
    add_block(&blockchain, block2);

    // Print & Save
    print_chain(blockchain);
    save_blockchain(blockchain, "blockchain.dat");

    // Load back
    Block *loaded_chain = load_blockchain("blockchain.dat");

    // Print loaded chain
    print_chain(loaded_chain);

    // Validate
    if (validate_chain(loaded_chain)) {
        printf("\nLoaded Blockchain is VALID ✅\n");
    } else {
        printf("\nLoaded Blockchain is INVALID ❌\n");
    }

    return 0;
}
