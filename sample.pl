#This is a Perl comment
my $name = "Gemini";
my @marks = (85, 90, 78);
my $total = 0;

foreach
   my $m(@marks)
   {
      $total += $m;
   }

print "Total for $name is: $total\n";