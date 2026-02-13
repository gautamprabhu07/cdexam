#include "ljs.h"

#define TableLength 30

struct SymbolEntry
{
   char lexeme[MAX_LEXEME];
   char type[20]; // var, let, const, or function
   char scope[20];
   struct SymbolEntry *next;
};

struct SymbolEntry *GLOBAL_TABLE[TableLength];
struct SymbolEntry *LOCAL_TABLES[TableLength];

int hash(char *str)
{
   int sum = 0;
   for (int i = 0; str[i] != '\0'; i++)
      sum += str[i];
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
   printf("%-15s %-15s %-15s\n", "Lexeme", "Declaration", "Scope");
   printf("-----------------------------------------------\n");
   for (int i = 0; i < TableLength; i++)
   {
      struct SymbolEntry *cur = TABLE[i];
      while (cur != NULL)
      {
         printf("%-15s %-15s %-15s\n", cur->lexeme, cur->type, cur->scope);
         cur = cur->next;
      }
   }
}

int main()
{
   FILE *fp = fopen("sample.js", "r");
   if (!fp)
      return 1;

   struct token tk;
   char currentDecl[20] = "";
   char currentScope[20] = "Global";
   int braceCount = 0;

   while (1)
   {
      tk = getNextToken(fp);
      if (strcmp(tk.type, "EOF") == 0)
         break;

      // 1. Capture JS Declaration Keywords
      if (strcmp(tk.type, "KEYWORD") == 0)
      {
         if (strcmp(tk.lexeme, "var") == 0 || strcmp(tk.lexeme, "let") == 0 ||
             strcmp(tk.lexeme, "const") == 0 || strcmp(tk.lexeme, "function") == 0)
         {
            strcpy(currentDecl, tk.lexeme);
         }
      }

      // 2. Process Identifiers
      if (strcmp(tk.type, "ID") == 0)
      {
         char idName[MAX_LEXEME];
         strcpy(idName, tk.lexeme);

         if (strcmp(currentDecl, "function") == 0)
         {
            insert(GLOBAL_TABLE, idName, "function", "Global");
            strcpy(currentScope, idName);
            strcpy(currentDecl, ""); // Reset
         }
         else if (strlen(currentDecl) > 0)
         {
            // Variable declaration found
            if (strcmp(currentScope, "Global") == 0)
               insert(GLOBAL_TABLE, idName, currentDecl, "Global");
            else
               insert(LOCAL_TABLES, idName, currentDecl, currentScope);

            // Reset decl unless followed by a comma (for: let a, b;)
            struct token peek = getNextToken(fp);
            if (strcmp(peek.lexeme, ",") != 0)
               strcpy(currentDecl, "");
         }
      }

      // 3. Scope Tracking
      if (strcmp(tk.lexeme, "{") == 0)
         braceCount++;
      if (strcmp(tk.lexeme, "}") == 0)
      {
         braceCount--;
         if (braceCount == 0)
            strcpy(currentScope, "Global");
      }
   }

   display(GLOBAL_TABLE, "GLOBAL SYMBOL TABLE");
   display(LOCAL_TABLES, "LOCAL SYMBOL TABLES");

   fclose(fp);
   return 0;
}