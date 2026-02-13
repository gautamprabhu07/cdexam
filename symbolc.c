#include "lac.h"

#define TableLength 30

/* Structure for Symbol Table Entry */
struct SymbolEntry
{
   char lexeme[MAX_LEXEME];
   char type[20];
   int size;
   char scope[20]; // Function name or "Global"
   struct SymbolEntry *next;
};

/* The Hash Tables */
struct SymbolEntry *GLOBAL_TABLE[TableLength];
struct SymbolEntry *LOCAL_TABLES[TableLength];

/* Helper to determine size based on type */
int getSize(char *type)
{
   if (strcmp(type, "int") == 0)
      return 4;
   if (strcmp(type, "float") == 0)
      return 4;
   if (strcmp(type, "double") == 0)
      return 8;
   if (strcmp(type, "char") == 0)
      return 1;
   if (strcmp(type, "bool") == 0)
      return 1;
   return 0;
}

/* Hash Function */
int hash(char *str)
{
   int sum = 0;
   for (int i = 0; str[i] != '\0'; i++)
      sum += str[i];
   return sum % TableLength;
}

/* Search Function */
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

/* Insert Function */
void insert(struct SymbolEntry *TABLE[], char *name, char *type, char *scope)
{
   if (search(TABLE, name))
      return; // Don't insert duplicates

   int val = hash(name);
   struct SymbolEntry *newNode = (struct SymbolEntry *)malloc(sizeof(struct SymbolEntry));
   strcpy(newNode->lexeme, name);
   strcpy(newNode->type, type);
   strcpy(newNode->scope, scope);
   newNode->size = getSize(type);
   newNode->next = TABLE[val];
   TABLE[val] = newNode;
}

/* Display Function */
void display(struct SymbolEntry *TABLE[], char *tableName)
{
   printf("\n--- %s ---\n", tableName);
   printf("%-15s %-10s %-10s %-15s\n", "Lexeme", "Type", "Size", "Scope");
   printf("--------------------------------------------------\n");
   for (int i = 0; i < TableLength; i++)
   {
      struct SymbolEntry *cur = TABLE[i];
      while (cur != NULL)
      {
         printf("%-15s %-10s %-10d %-15s\n", cur->lexeme, cur->type, cur->size, cur->scope);
         cur = cur->next;
      }
   }
}

/* Main Processing Logic */
int main()
{
   FILE *fp = fopen("sample.c", "r");
   if (!fp)
   {
      printf("Error opening file\n");
      return 1;
   }

   struct token tk;
   char currentType[20] = "";
   char currentScope[20] = "Global";
   int braceCount = 0;

   while (1)
   {
      tk = getNextToken(fp);
      if (strcmp(tk.type, "EOF") == 0)
         break;

      // 1. Capture Type for next identifier
      if (strcmp(tk.type, "KEYWORD") == 0)
      {
         if (strcmp(tk.lexeme, "int") == 0 || strcmp(tk.lexeme, "float") == 0 ||
             strcmp(tk.lexeme, "void") == 0 || strcmp(tk.lexeme, "char") == 0)
         {
            strcpy(currentType, tk.lexeme);
         }
      }

      // 2. Process Identifiers
      if (strcmp(tk.type, "ID") == 0)
      {
         char idName[MAX_LEXEME];
         strcpy(idName, tk.lexeme);

         // Look ahead to see if it's a function or variable
         struct token next = getNextToken(fp);

         if (strcmp(next.lexeme, "(") == 0)
         {
            // It's a Function -> Global Table
            insert(GLOBAL_TABLE, idName, currentType, "Global");
            strcpy(currentScope, idName); // Update scope to this function
         }
         else if (strcmp(next.lexeme, ",") == 0 || strcmp(next.lexeme, ";") == 0 ||
                  strcmp(next.lexeme, ")") == 0 || strcmp(next.lexeme, "[") == 0)
         {
            // It's a Variable -> Local Table
            if (strlen(currentType) > 0)
            {
               insert(LOCAL_TABLES, idName, currentType, currentScope);
            }
         }
         // Put back the token we looked ahead at if it's not handled
      }

      // 3. Track Scope using Braces
      if (strcmp(tk.lexeme, "{") == 0)
         braceCount++;
      if (strcmp(tk.lexeme, "}") == 0)
      {
         braceCount--;
         if (braceCount == 0)
            strcpy(currentScope, "Global"); // Back to global scope
      }
   }

   display(GLOBAL_TABLE, "GLOBAL SYMBOL TABLE");
   display(LOCAL_TABLES, "LOCAL SYMBOL TABLES");

   fclose(fp);
   return 0;
}