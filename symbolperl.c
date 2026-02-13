#include "lperl.h"

#define TableLength 30

struct SymbolEntry
{
   char lexeme[MAX_LEXEME];
   char category[20]; // Scalar, Array, Hash, or Subroutine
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

void insert(struct SymbolEntry *TABLE[], char *name, char *category, char *scope)
{
   if (search(TABLE, name))
      return;
   int val = hash(name);
   struct SymbolEntry *newNode = (struct SymbolEntry *)malloc(sizeof(struct SymbolEntry));
   strcpy(newNode->lexeme, name);
   strcpy(newNode->category, category);
   strcpy(newNode->scope, scope);
   newNode->next = TABLE[val];
   TABLE[val] = newNode;
}

void display(struct SymbolEntry *TABLE[], char *tableName)
{
   printf("\n--- %s ---\n", tableName);
   printf("%-20s %-15s %-15s\n", "Lexeme", "Category", "Scope");
   printf("----------------------------------------------------\n");
   for (int i = 0; i < TableLength; i++)
   {
      struct SymbolEntry *cur = TABLE[i];
      while (cur != NULL)
      {
         printf("%-20s %-15s %-15s\n", cur->lexeme, cur->category, cur->scope);
         cur = cur->next;
      }
   }
}

int main()
{
   FILE *fp = fopen("sample.pl", "r");
   if (!fp)
      return 1;

   struct token tk;
   char currentScope[20] = "Global";
   int braceCount = 0;

   while (1)
   {
      tk = getNextToken(fp);
      if (strcmp(tk.type, "EOF") == 0)
         break;

      // 1. Detect Subroutines (sub name)
      if (strcmp(tk.lexeme, "sub") == 0)
      {
         struct token nameTk = getNextToken(fp);
         if (strcmp(nameTk.type, "ID") == 0)
         {
            insert(GLOBAL_TABLE, nameTk.lexeme, "Subroutine", "Global");
            strcpy(currentScope, nameTk.lexeme);
         }
      }

      // 2. Detect Variables with Sigils
      if (strcmp(tk.type, "VARIABLE") == 0)
      {
         char category[20];
         if (tk.lexeme[0] == '$')
            strcpy(category, "Scalar");
         else if (tk.lexeme[0] == '@')
            strcpy(category, "Array");
         else if (tk.lexeme[0] == '%')
            strcpy(category, "Hash");

         if (strcmp(currentScope, "Global") == 0)
            insert(GLOBAL_TABLE, tk.lexeme, category, "Global");
         else
            insert(LOCAL_TABLES, tk.lexeme, category, currentScope);
      }

      // 3. Simple Scope Tracking
      if (strcmp(tk.lexeme, "{") == 0)
         braceCount++;
      if (strcmp(tk.lexeme, "}") == 0)
      {
         braceCount--;
         if (braceCount == 0)
            strcpy(currentScope, "Global");
      }
   }

   display(GLOBAL_TABLE, "PERL GLOBAL TABLE");
   display(LOCAL_TABLES, "PERL LOCAL TABLE");
   fclose(fp);
   return 0;
}