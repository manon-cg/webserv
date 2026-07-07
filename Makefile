# Project Name
NAME	:= webserv

# Directories
SRCDIR		:= src
OBJDIR		:= obj
INCDIR		:= include

# Compiler and flags
CXX			:= c++
CXXFLAGS	:= -Wall
CXXFLAGS	+= -Wextra
CXXFLAGS	+= -Werror
CXXFLAGS	+= -MMD
CXXFLAGS	+= -MP
CXXFLAGS	+= -gdwarf-4 # this is to get valgrind working
# CXXFLAGS	+= -g
CXXFLAGS	+= -std=c++23
CPPFLAGS	:= -I $(INCDIR)
ifndef VERBOSE
MAKEFLAGS	+= --no-print-directory
endif

SRCS := $(SRCDIR)/config/Config.cpp \
		$(SRCDIR)/config/config_parsing.cpp \
		$(SRCDIR)/config/LocationConfig.cpp \
		$(SRCDIR)/config/ServerConfig.cpp \
		$(SRCDIR)/http/HTTPParser.cpp \
		$(SRCDIR)/http/HTTPResponse.cpp \
		$(SRCDIR)/http/HTTPRules.cpp \
		$(SRCDIR)/main.cpp \
		$(SRCDIR)/server/Client.cpp \
		$(SRCDIR)/server/handle_request.cpp \
		$(SRCDIR)/server/handle_response.cpp \
		$(SRCDIR)/server/server_loop.cpp \
		$(SRCDIR)/server/Server.cpp \
		$(SRCDIR)/server/server_loop_utils.cpp \
		$(SRCDIR)/utils/enum_utils.cpp \
		$(SRCDIR)/utils/epoll_utils.cpp \
		$(SRCDIR)/utils/ft.cpp \

OBJS	:= $(patsubst $(SRCDIR)/%.cpp,$(OBJDIR)/%.o,$(SRCS))
DEPS	:= $(OBJS:.o=.d)

$(OBJDIR)/%.o: $(SRCDIR)/%.cpp Makefile
	@mkdir -p $(dir $@)
	@echo $(BLUE)Compiling $<$(RESET)
	@$(CXX) $(CXXFLAGS) $(CPPFLAGS) -c $< -o $@

.PHONY: all
all: $(NAME)

$(NAME): $(OBJS)
	@$(CXX) $(OBJS) -o $(NAME)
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

LLVM_VERSION = 21.1.8
LLVM_TAR = LLVM-$(LLVM_VERSION)-Linux-X64.tar.xz
LLVM_DIR = $(HOME)/sgoinfre/LLVM-$(LLVM_VERSION)-Linux-X64

install_cpp23: download_cpp23 move_cpp23_to_home add_local_cpp23_to_path

download_cpp23:
	wget -P $(HOME)/sgoinfre https://github.com/llvm/llvm-project/releases/download/llvmorg-$(LLVM_VERSION)/$(LLVM_TAR)
	tar -xf $(HOME)/sgoinfre/$(LLVM_TAR) -C $(HOME)/sgoinfre

move_cpp23_to_home:
	# Create target directories if they don't exist
	mkdir -p $(HOME)/.local/lib/x86_64-unknown-linux-gnu
	mkdir -p $(HOME)/.local/bin

	# Copy the libraries
	cp -r $(LLVM_DIR)/lib/x86_64-unknown-linux-gnu/* \
	      $(HOME)/.local/lib/x86_64-unknown-linux-gnu/

	# Create/update symlink for c++
	ln -sf $(LLVM_DIR)/bin/clang++ \
	       $(HOME)/.local/bin/c++

add_local_cpp23_to_path:
	# Ensure ~/.local/bin is at the front of PATH in bashrc
	grep -qxF 'export PATH="$(HOME)/.local/bin:$$PATH"' $(HOME)/.bashrc || \
	echo 'export PATH="$(HOME)/.local/bin:$$PATH"' >> $(HOME)/.bashrc

	# Ensure ~/.local/bin is at the front of PATH in zshrc
	grep -qxF 'export PATH="$(HOME)/.local/bin:$$PATH"' $(HOME)/.zshrc || \
	echo 'export PATH="$(HOME)/.local/bin:$$PATH"' >> $(HOME)/.zshrc

	@printf "$(COLOUR_GREEN)Make sure to source your shell config file \
	for the changes in path to register!\n$(COLOUR_END)"

.PHONY += install_cpp23 download_cpp23 move_cpp23_to_home add_local_cpp23_to_path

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