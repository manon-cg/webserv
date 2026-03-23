# Project Name
NAME	:= webserv

# Directories
SRCDIR		:= src
OBJDIR		:= obj
INCDIR		:= include

# Compiler and flags
CXX			:= c++
CXXFLAGS	:= -Wall -Wextra -Werror
CXXFLAGS	+= -std=c++20
CXXFLAGS	+= -MMD
CXXFLAGS	+= -MP
CXXFLAGS	+= -g
CPPFLAGS	:= -I $(INCDIR)
ifndef VERBOSE
MAKEFLAGS	+= --no-print-directory
endif

SRCS	:= $(shell find $(SRCDIR) -name "*.cpp")
OBJS	:= $(patsubst $(SRCDIR)/%.cpp,$(OBJDIR)/%.o,$(SRCS))
DEPS	:= $(OBJS:.o=.d)

$(OBJDIR)/%.o: $(SRCDIR)/%.cpp Makefile
	@mkdir -p $(dir $@)
	@echo $(BLUE)Compiling $<$(RESET)
	@$(CXX) $(CXXFLAGS) $(CPPFLAGS) -c $< -o $@

.PHONY: all
all: $(NAME)

$(NAME): $(OBJS)
	@$(CXX) $(CXXFLAGS) $(OBJS) -o $(NAME)
	@echo $(GREEN)$(NAME) compiled$(RESET)

.PHONY: clean
clean:
	@echo $(BRIGHT_RED)Removing $(OBJDIR)$(RESET)
	@rm -rf $(OBJDIR)
	@echo $(BRIGHT_RED)$(OBJDIR) removed$(RESET)

.PHONY: fclean
fclean: clean
	@echo $(BRIGHT_RED)Removing $(NAME)$(RESET)
	@rm -f $(NAME)
	@echo $(BRIGHT_RED)$(NAME) removed$(RESET)

.PHONY: re
re: fclean all

-include $(DEPS)

##############
# UNIT TESTS #
##############

# TESTDIR		:= tests
# TESTOBJDIR	:= $(TESTDIR)/obj
# TESTSRCDIR	:= $(TESTDIR)/src

# TESTSRCS	:= $(wildcard *.cpp)
# TESTPATH	:= $(addprefix $(TESTSRCDIR)/,$(TESTSRCS))
# TESTOBJS	:= $(patsubst $(TESTSRCDIR)%,$(TESTOBJDIR)%,$(TESTPATH:.cpp=.o))
# TESTDEPS	:= $(TESTOBJS:.o=.d)
# TESTEXES	:= $(patsubst $(SRCDIR)%,$(TESTDIR)%,$(SRCPATH:.cpp=.test))

# $(TESTOBJDIR)/%.o: $(TESTSRCDIR)/%.c Makefile | $(TESTOBJDIR)
# 	@echo $(BLUE)Compiling $@$(RESET)

# $(TESTDIR):
# 	@mkdir -p $@

# -include $(TESTDEPS)

# Colors
BLACK	:= "\033[0;30m"
RED		:= "\033[0;31m"
GREEN	:= "\033[0;32m"
YELLOW	:= "\033[0;33m"
BLUE	:= "\033[0;34m"
PURPLE	:= "\033[0;35m"
CYAN	:= "\033[0;36m"
WHITE	:= "\033[0;37m"

BRIGHT_RED	:= "\033[0;91m"
BRIGHT_BLUE	:= "\033[0;94m"

RESET	:= "\033[0m"