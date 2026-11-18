DISKS := $(patsubst disks/%/,%,$(wildcard disks/*/))
IMAGES := $(DISKS:%=build/%.flp)
TOOL := tools/minixfs.py

all: $(IMAGES)

.SECONDEXPANSION:
build/%.flp: $(TOOL) $$(shell find disks/$$* 2>/dev/null) $$(wildcard disks/$$*.meta)
	$(TOOL) pack -u disks/$* $@

# make pull D=bash : copy changes made inside the VM back into disks/bash
pull:
	@test -n "$(D)" || { echo "usage: make pull D=<disk>"; exit 1; }
	$(TOOL) unpack -f build/$(D).flp disks/$(D)

# make diff D=bash : show what the VM changed, without writing anything
diff:
	@test -n "$(D)" || { echo "usage: make diff D=<disk>"; exit 1; }
	$(TOOL) unpack -n build/$(D).flp disks/$(D)

list:
	@echo $(DISKS)

.PHONY: all pull diff list
