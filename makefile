BUILD_FOLDER=build
SRC_FOLDER=src

all: $(BUILD_FOLDER)/server

docker: $(BUILD_FOLDER)/server
	docker build -t c-server .

run-docker: docker
	docker run -p 8080:8080 c-server

$(BUILD_FOLDER)/http.o: $(SRC_FOLDER)/lib/http/http.c
	mkdir -p $(BUILD_FOLDER)
	gcc -c $(SRC_FOLDER)/lib/http/http.c -o $(BUILD_FOLDER)/http.o

$(BUILD_FOLDER)/net.o: $(SRC_FOLDER)/lib/net/socket.c
	mkdir -p $(BUILD_FOLDER)
	gcc -c $(SRC_FOLDER)/lib/net/socket.c -o $(BUILD_FOLDER)/net.o

$(BUILD_FOLDER)/server.o: $(SRC_FOLDER)/lib/server/server.c
	mkdir -p $(BUILD_FOLDER)
	gcc -c $(SRC_FOLDER)/lib/server/server.c -o $(BUILD_FOLDER)/server.o

$(BUILD_FOLDER)/server: $(SRC_FOLDER)/main.c $(BUILD_FOLDER)/server.o $(BUILD_FOLDER)/http.o $(BUILD_FOLDER)/net.o
	mkdir -p $(BUILD_FOLDER)
	gcc -o $(BUILD_FOLDER)/server $(SRC_FOLDER)/main.c $(BUILD_FOLDER)/server.o $(BUILD_FOLDER)/http.o $(BUILD_FOLDER)/net.o