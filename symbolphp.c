#include "lphp.h"

#define TableLength 30

struct SymbolEntry
{
   char lexeme[MAX_LEXEME];
   char type[20];
   char scope[20];
   struct SymbolEntry *next;
};

struct SymbolEntry *GLOBAL_TABLE[TableLength];
struct SymbolEntry *LOCAL_TABLES[TableLength];

int hash(char *str)
{
   int sum = 0;
   for (int i = 0; str[i] != '\0'; i++)
      sum += (int)str[i];
   return sum % TableLength;
}

struct SymbolEntry *search(struct SymbolEntry *TABLE[], char *name)
{
   int val = hash(name);
   struct SymbolEntry *cur = TABLE[val];
   while (cur != NULL)
   {
      if (strcmp(cur->lexeme, name) == 0)
         return cur;
      cur = cur->next;
   }
   return NULL;
}

void insert(struct SymbolEntry *TABLE[], char *name, char *type, char *scope)
{
   if (search(TABLE, name))
      return;
   int val = hash(name);
   struct SymbolEntry *newNode = (struct SymbolEntry *)malloc(sizeof(struct SymbolEntry));
   strcpy(newNode->lexeme, name);
   strcpy(newNode->type, type);
   strcpy(newNode->scope, scope);
   newNode->next = TABLE[val];
   TABLE[val] = newNode;
}

void display(struct SymbolEntry *TABLE[], char *tableName)
{
   printf("\n--- %s ---\n", tableName);
   printf("%-20s %-15s %-15s\n", "Lexeme ($)", "Category", "Scope");
   printf("----------------------------------------------------\n");
   for (int i = 0; i < TableLength; i++)
   {
      struct SymbolEntry *cur = TABLE[i];
      while (cur != NULL)
      {
         printf("%-20s %-15s %-15s\n", cur->lexeme, cur->type, cur->scope);
         cur = cur->next;
      }
   }
}

int main()
{
   FILE *fp = fopen("sample.php", "r");
   if (!fp)
   {
      printf("Error opening file\n");
      return 1;
   }

   struct token tk;
   char currentScope[20] = "Global";
   int braceCount = 0;

   while (1)
   {
      tk = getNextToken(fp);
      if (strcmp(tk.type, "EOF") == 0)
         break;

      // 1. Detect Functions
      if (strcmp(tk.lexeme, "function") == 0)
      {
         struct token nameTk = getNextToken(fp);
         if (strcmp(nameTk.type, "ID") == 0)
         {
            insert(GLOBAL_TABLE, nameTk.lexeme, "Function", "Global");
            strcpy(currentScope, nameTk.lexeme);
         }
      }

      // 2. Detect Variables (Starting with $)
      if (strcmp(tk.type, "VARIABLE") == 0)
      {
         if (strcmp(currentScope, "Global") == 0)
            insert(GLOBAL_TABLE, tk.lexeme, "Variable", "Global");
         else
            insert(LOCAL_TABLES, tk.lexeme, "Variable", currentScope);
      }

      // 3. Track Scope
      if (strcmp(tk.lexeme, "{") == 0)
         braceCount++;
      if (strcmp(tk.lexeme, "}") == 0)
      {
         braceCount--;
         if (braceCount == 0)
            strcpy(currentScope, "Global");
      }
   }

   display(GLOBAL_TABLE, "PHP GLOBAL SYMBOL TABLE");
   display(LOCAL_TABLES, "PHP LOCAL SYMBOL TABLES");
   fclose(fp);
   return 0;
}