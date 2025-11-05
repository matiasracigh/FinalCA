# Compiler settings
CXX = g++
MPICXX = mpicxx
CXXFLAGS = -std=c++17 -O3 -Wall -Wextra
OPENMP_FLAGS = -fopenmp
MPI_FLAGS =

# Targets
all: crossfade_seq crossfade_openmp crossfade_mpi verify_correctness

crossfade_seq: src/crossfade_seq.cpp src/stb_image.h src/stb_image_write.h
	$(CXX) $(CXXFLAGS) -I. src/crossfade_seq.cpp -o crossfade_seq

crossfade_openmp: src/crossfade_openmp.cpp src/stb_image.h src/stb_image_write.h
	$(CXX) $(CXXFLAGS) $(OPENMP_FLAGS) -I. src/crossfade_openmp.cpp -o crossfade_openmp

crossfade_mpi: src/crossfade_mpi.cpp src/stb_image.h src/stb_image_write.h
	$(MPICXX) $(CXXFLAGS) $(MPI_FLAGS) -I. src/crossfade_mpi.cpp -o crossfade_mpi

verify_correctness: src/verify_correctness.cpp src/stb_image.h
	$(CXX) $(CXXFLAGS) -I. src/verify_correctness.cpp -o verify_correctness

clean:
	rm -f crossfade_seq crossfade_openmp crossfade_mpi verify_correctness

.PHONY: all clean