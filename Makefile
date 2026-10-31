NAME     = Gomoku

CXX      = c++
CXXFLAGS = -std=c++17 -Wall -Wextra -Werror -O3 -march=native
CPPFLAGS = -Iengine/include -MMD -MP

SRCS     = engine/server_main.cpp \
           engine/src/Rules.cpp \
           engine/src/AI.cpp

OBJ_DIR  = obj
OBJS     = $(SRCS:%.cpp=$(OBJ_DIR)/%.o)
DEPS     = $(OBJS:.o=.d)

# ---- Build the program ----

all: $(NAME)

$(NAME): $(OBJS)
	$(CXX) $(CXXFLAGS) $(OBJS) -o $(NAME)

$(OBJ_DIR)/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) -c $< -o $@

# ---- Install the web dependencies (only if missing) ----

install:
	@test -d backend/node_modules  || npm --prefix backend install
	@test -d frontend/node_modules || npm --prefix frontend install

# ---- Start the game: API + WebSocket server + web interface ----
# Open http://localhost:5173 and press Ctrl+C to stop everything.

run: all install
	@trap 'kill 0' INT TERM EXIT; \
	node backend/api.js & \
	node backend/server.js & \
	(cd frontend && node node_modules/vite/bin/vite.js --port 5173 --strictPort) & \
	wait

# ---- Cleaning ----

clean:
	rm -rf $(OBJ_DIR)

fclean: clean
	rm -f $(NAME)

re: fclean all

-include $(DEPS)

.PHONY: all install run clean fclean re