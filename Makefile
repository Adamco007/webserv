# **************************************************************************** #
#                                                                              #
#                                                         :::      ::::::::    #
#    Makefile                                           :+:      :+:    :+:    #
#                                                     +:+ +:+         +:+      #
#    By: yalnaani <yalnaani@student.42.fr>          +#+  +:+       +#+         #
#                                                 +#+#+#+#+#+   +#+            #
#    Created: 2025/08/07 11:41:41 by yalnaani          #+#    #+#              #
#    Updated: 2025/12/30 14:19:38 by yalnaani         ###   ########.fr        #
#                                                                              #
# **************************************************************************** #

# **************************************************************************** #
########################            COMPILER          ##########################
# **************************************************************************** #

CC = c++

# **************************************************************************** #
########################         Executable Names    ###########################
# **************************************************************************** #

BIN_DIR = ./
NAME = $(BIN_DIR)/webserv

# **************************************************************************** #
########################           Directories       ###########################
# **************************************************************************** #

SRCS_DIR = ./src
OBJ_DIR = ./obj
INCLUDE_DIR = ./include

#scripts
#CONFIG_DIR = $(SRCS_DIR)/config
UTILS_DIR = $(SRCS_DIR)/utils
SERV_DIR = $(SRCS_DIR)/server
EXEC_DIR = $(SRCS_DIR)/executor
HTTP_DIR = $(SRCS_DIR)/http
LOGGER_DIR = $(SRCS_DIR)/logger

#include
#IN_CONFIG_DIR = $(INCLUDE_DIR)/config
IN_LIB_DIR = $(INCLUDE_DIR)/libraries
IN_UTILS_DIR = $(INCLUDE_DIR)/utils
IN_SERV_DIR = $(INCLUDE_DIR)/server
IN_EXEC_DIR = $(INCLUDE_DIR)/executor
IN_HTTP_DIR = $(INCLUDE_DIR)/http
IN_LOGGER_DIR = $(INCLUDE_DIR)/logger

# **************************************************************************** #
########################        Compiler Flags       ###########################
# **************************************************************************** #

INCLUDE_FLAGS = -I$(INCLUDE_DIR) -I$(IN_UTILS_DIR) -I$(IN_SERV_DIR) -I$(IN_EXEC_DIR) -I$(IN_HTTP_DIR) -I$(IN_LIB_DIR) -I$(IN_LOGGER_DIR)
CPP_FLAGS = -Wall -Wextra -Werror -std=c++98 $(INCLUDE_FLAGS)
FLAGS = $(CPP_FLAGS)

# **************************************************************************** #
########################         Source Files        ###########################
# **************************************************************************** #

MAIN_SOURCES = main.cpp
#CONF_SOURCES = config.cpp config_wrapper.cpp location_conf.cpp server_conf.cpp
UTILS_SOURCES = utils.cpp
SERV_SOURCES = client.cpp errorpage.cpp locationblock.cpp mainserver.cpp nonstaticlocationblock.cpp socket.cpp \
				staticlocationblock.cpp virtualserver.cpp
				
HTTP_SOURCE = request.cpp response.cpp
EXEC_SOURCE = cgimanager.cpp
LOGGER_SOURCE = logger.cpp

# **************************************************************************** #
########################         Object Files        ###########################
# **************************************************************************** #

OBJS = $(addprefix $(OBJ_DIR)/, \
	$(MAIN_SOURCES:.cpp=.o) \
	$(addprefix utils/,$(UTILS_SOURCES:.cpp=.o)) \
	$(addprefix server/,$(SERV_SOURCES:.cpp=.o)) \
	$(addprefix http/,$(HTTP_SOURCE:.cpp=.o)) \
	$(addprefix executor/,$(EXEC_SOURCE:.cpp=.o)) \
	$(addprefix logger/,$(LOGGER_SOURCE:.cpp=.o)) \
)

# **************************************************************************** #
########################        Build Targets        ###########################
# **************************************************************************** #

all: $(NAME)

$(NAME): $(OBJS)
	@mkdir -p $(BIN_DIR)
	$(CC) $(FLAGS) $^ -o $@

# **************************************************************************** #
########################     Compile Object Files    ###########################
# **************************************************************************** #

$(OBJ_DIR)/%.o: $(SRCS_DIR)/%.cpp
	@mkdir -p $(dir $@)
	$(CC) $(FLAGS) -c $< -o $@

$(OBJ_DIR)/config/%.o: $(CONFIG_DIR)/%.cpp
	@mkdir -p $(dir $@)
	$(CC) $(FLAGS) -c $< -o $@

$(OBJ_DIR)/utils/%.o: $(UTILS_DIR)/%.cpp
	@mkdir -p $(dir $@)
	$(CC) $(FLAGS) -c $< -o $@

# **************************************************************************** #
########################             Clean           ###########################
# **************************************************************************** #

clean:
	rm -rf $(OBJ_DIR)

fclean: clean
	rm -f $(NAME)

re: fclean all

.PHONY: all clean fclean re
