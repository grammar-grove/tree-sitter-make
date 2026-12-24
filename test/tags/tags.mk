TOOL ?= cc
# <- definition.variable
NOW != date
# <- definition.variable
OUT = $(TOOL:.c=.o)
# <- definition.variable
#       ^ reference.variable

include rules.mk
#       ^ reference.module

define pack
tar cf out.tar .
endef

.PHONY: build

build: deps
# <- definition.function
	$(call pack)
#         ^ reference.call
	$(TOOL) -v
#   ^ reference.variable

%.o: %.c
