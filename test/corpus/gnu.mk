==========================================
Substitution reference with an empty pattern
==========================================

A = $(B:=.dSYM)

---

(makefile
  (variable_assignment
    (word)
    (text
      (substitution_reference
        (word)
        (word)))))

==========================================
Substitution reference with blanks in the replacement
==========================================

ECHO1 = $(V:1=@ :)

---

(makefile
  (variable_assignment
    (word)
    (text
      (substitution_reference
        (word)
        (word)
        (word)))))

==========================================
Brace-delimited function calls
==========================================

A = ${wildcard *.c} b
B = ${subst :, ,${A}}
C = ${shell echo ${A}}

---

(makefile
  (variable_assignment
    (word)
    (text
      (function_call
        (arguments
          (text)))))
  (variable_assignment
    (word)
    (text
      (function_call
        (arguments
          (text
            (variable_reference
              (word)))))))
  (variable_assignment
    (word)
    (text
      (shell_function
        (shell_command
          (variable_reference
            (word)))))))

==========================================
Function call with no argument text
==========================================

$(info )

---

(makefile
  (function_call))

==========================================
Exported define
==========================================

export define F
x
endef
unexport define G
y
endef

---

(makefile
  (export_directive
    (define_directive
      (word)
      (raw_text)))
  (unexport_directive
    (define_directive
      (word)
      (raw_text))))

==========================================
Combined variable modifiers
==========================================

override private export A = 1

---

(makefile
  (override_directive
    (private_directive
      (export_directive
        (variable_assignment
          (word)
          (text))))))

==========================================
Comment continued with a backslash
==========================================

A = 1 # note \
still the comment
B = 2

---

(makefile
  (variable_assignment
    (word)
    (text)
    (comment))
  (variable_assignment
    (word)
    (text)))

==========================================
Target names outside ASCII and with tildes or escaped colons
==========================================

é: b é.o
~/x^: y
a\:b: c

---

(makefile
  (rule
    (targets
      (word))
    (prerequisites
      (word)
      (word)))
  (rule
    (targets
      (word))
    (prerequisites
      (word)))
  (rule
    (targets
      (word))
    (prerequisites
      (word))))
