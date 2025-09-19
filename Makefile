ptt: picture-to-text.cpp
	g++ -O2 -std=c++17 picture-to-text.cpp `pkg-config --cflags --libs tesseract lept` -o $@
