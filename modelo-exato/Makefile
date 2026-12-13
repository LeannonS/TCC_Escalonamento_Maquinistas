
##########################################################################
# [EN] Build file for the RSCP driver-only solver (Gurobi C API, instance
# set A). Adjust the two -I include paths and the Gurobi library paths
# below to match the local Gurobi installation before building.
# NOTE (as-is, not modified here): SRCS below lists src/modelFerias.c, but
# this directory's src/ only contains main.c, model.c, rscpUTIL.c and
# util.c (modelFerias.c lives in the sibling rscp_VACATION_GRB project) -
# this line likely needs src/modelFerias.c removed to build cleanly.

# Compilador
# [EN] Compiler
C = gcc

# Flags de compilação
# [EN] Compile flags: -I points at this project's headers and at the
# Gurobi C headers.
CFLAGS  = -w -O2 -g
CFLAGS += -I/home/gpantuza/RSCP/rscp_DRIVERS_GRB/include
CFLAGS += -I/home/leannon/Downloads/gurobi13.0.2_linux64/gurobi1302/linux64/include

# Flags de linkagem
# [EN] Link flags: Gurobi library search path and the specific Gurobi
# shared/static libraries to link against.
CLINKFLAGS = -L/home/leannon/Downloads/gurobi13.0.2_linux64/gurobi1302/linux64/lib
LDLIBS = -lgurobi_c++ -lgurobi130 -lm -lpthread -ldl



# Arquivos-fonte
# [EN] Source files
SRCS = src/main.c src/rscpUTIL.c src/modelFerias.c

# Nome do executável
# [EN] Output executable name
TARGET = rscpGRB

# Regra principal
# [EN] Main build rule
$(TARGET): $(SRCS)
	$(C) $(CFLAGS) $(CLINKFLAGS) -o $@ $^ $(LDLIBS)

# Limpeza
# [EN] Clean rule
clean:
	rm -f *.o $(TARGET)


