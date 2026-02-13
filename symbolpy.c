#include "lpy.h"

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
   printf("%-15s %-15s %-15s\n", "Lexeme", "Object Type", "Scope");
   printf("---------------------------------------------\n");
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
   FILE *fp = fopen("sample.py", "r");
   if (!fp)
      return 1;

   struct token tk;
   char currentScope[20] = "Global";

   while (1)
   {
      tk = getNextToken(fp);
      if (strcmp(tk.type, "EOF") == 0)
         break;

      // 1. Detect Function (def identifier)
      if (strcmp(tk.lexeme, "def") == 0)
      {
         struct token nameTk = getNextToken(fp);
         if (strcmp(nameTk.type, "ID") == 0)
         {
            insert(GLOBAL_TABLE, nameTk.lexeme, "function", "Global");
            strcpy(currentScope, nameTk.lexeme);
         }
      }

      // 2. Detect Variable (identifier = ...)
      if (strcmp(tk.type, "ID") == 0)
      {
         char idName[MAX_LEXEME];
         strcpy(idName, tk.lexeme);

         struct token next = getNextToken(fp);
         if (strcmp(next.type, "ASSIGN_OP") == 0)
         {
            // If we are in global or function, insert into appropriate table
            if (strcmp(currentScope, "Global") == 0)
               insert(GLOBAL_TABLE, idName, "variable", "Global");
            else
               insert(LOCAL_TABLES, idName, "variable", currentScope);
         }
      }

      // 3. Simple Return check to "exit" function scope
      if (strcmp(tk.lexeme, "return") == 0)
      {
         // Note: Real Python uses indentation, this is a simplified scope reset
         // strcpy(currentScope, "Global");
      }
   }

   display(GLOBAL_TABLE, "GLOBAL SYMBOL TABLE");
   display(LOCAL_TABLES, "LOCAL SYMBOL TABLES");
   fclose(fp);
   return 0;
}