================================================================================
Brackets, braces, exclamation marks and commas in names
================================================================================

obj[1].o {a,b}.o foo!bar: rcs,v *.[ch]
X!=date
Y!x = 1
a,b := 2

--------------------------------------------------------------------------------

(makefile
  (rule
    (targets
      (word)
      (word)
      (word))
    (prerequisites
      (concatenation
        (word)
        (word))
      (word)))
  (shell_assignment
    (word)
    (shell_command))
  (variable_assignment
    (word)
    (text))
  (variable_assignment
    (concatenation
      (word)
      (word))
    (text)))
