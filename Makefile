# CXX = g++
# CXXFLAGS = -std=c++17 -Wall -Iengine
# SFML_LIBS = -lsfml-graphics -lsfml-window -lsfml-system

# all: gui_main gui_main_ai

# # Local Game Target
# gui_main: engine/gui_main.o engine/src/Rules.o
# 	$(CXX) engine/gui_main.o engine/src/Rules.o -o gui_main $(SFML_LIBS)

# # AI Game Target
# gui_main_ai: engine/gui_main_ai.o engine/src/Rules.o engine/src/AI.o
# 	$(CXX) engine/gui_main_ai.o engine/src/Rules.o engine/src/AI.o -o gui_main_ai $(SFML_LIBS)

# # Object Rules
# engine/gui_main.o: engine/gui_main.cpp
# 	$(CXX) $(CXXFLAGS) -c engine/gui_main.cpp -o engine/gui_main.o

# engine/gui_main_ai.o: engine/gui_main_ai.cpp
# 	$(CXX) $(CXXFLAGS) -c engine/gui_main_ai.cpp -o engine/gui_main_ai.o

# engine/src/Rules.o: engine/src/Rules.cpp
# 	$(CXX) $(CXXFLAGS) -c engine/src/Rules.cpp -o engine/src/Rules.o

# engine/src/AI.o: engine/src/AI.cpp
# 	$(CXX) $(CXXFLAGS) -c engine/src/AI.cpp -o engine/src/AI.o

# # Cleanup
# clean:
# 	rm -f gui_main gui_main_ai engine/gui_main.o engine/gui_main_ai.o engine/src/Rules.o engine/src/AI.o



NAME		= Gomoku
 
CXX			= c++
CXXFLAGS	= -std=c++17 -Wall -Wextra -Werror -O2
CPPFLAGS	= -Iengine/include -MMD -MP
 
SRC_DIR		= .
OBJ_DIR		= obj
 
SRCS		= engine/server_main.cpp \
			  engine/src/Rules.cpp \
			  engine/src/AI.cpp
 
OBJS		= $(SRCS:%.cpp=$(OBJ_DIR)/%.o)
DEPS		= $(OBJS:.o=.d)
 
all: $(NAME)
 
$(NAME): $(OBJS)
	$(CXX) $(CXXFLAGS) $(OBJS) -o $(NAME)
 
$(OBJ_DIR)/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) -c $< -o $@
 
clean:
	rm -rf $(OBJ_DIR)
 
fclean: clean
	rm -f $(NAME)
 
re: fclean all
 
-include $(DEPS)
 
.PHONY: all clean fclean re
 