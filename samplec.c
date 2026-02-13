/*
   Program Name: Student Grade Calculator
   Description : This program calculates the average marks
                 and prints the grade of a student.
*/

#include <stdio.h>  // Standard input-output header
#include <stdlib.h> // Standard library header

#define MAX_MARKS 100 // Macro definition

// Function declaration
float calculateAverage(int total, int subjects);

int main()
{
   int subjects;       // number of subjects
   int totalMarks = 0; // total marks
   int i;              // loop variable
   float average;      // average marks

   printf("#Enter number of subjects: ");
   scanf("%d", &subjects);

   // Loop to read marks
   for (i = 1; i <= subjects; i++)
   {
      int marks;
      printf("#Enter marks for subject %d: ", i);
      scanf("%d", &marks);

      if (marks > MAX_MARKS)
      {
         printf("//Invalid marks entered!\n");
         return 1;
      }

      totalMarks = totalMarks + marks;
   }

   // Function call
   average = calculateAverage(totalMarks, subjects);

   // Decision making
   if (average >= 90)
      printf("Grade: A\n");
   else if (average >= 75)
      printf("Grade: B\n");
   else if (average >= 60)
      printf("Grade: C\n");
   else
      printf("Grade: D\n");

   printf("Average Marks = %.2f\n", average);

   return 0;
}

// Function definition
float calculateAverage(int total, int subjects)
{
   return (float)total / subjects;
}