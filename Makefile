CXX      = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -O2 -Iinclude
DEPFLAGS = -MMD -MP
SRC      = $(wildcard src/*.cpp)
OBJDIR   = tmp
OBJ      = $(patsubst src/%.cpp,$(OBJDIR)/%.o,$(SRC))
DEPS     = $(OBJ:.o=.d)
TARGET   = ds_course

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CXX) $(CXXFLAGS) -o $@ $(OBJ)

$(OBJDIR)/%.o: src/%.cpp | $(OBJDIR)
	$(CXX) $(CXXFLAGS) $(DEPFLAGS) -c $< -o $@

$(OBJDIR):
	mkdir -p $(OBJDIR)

clean:
	rm -rf $(OBJDIR) $(TARGET)

-include $(DEPS)

.PHONY: all clean
