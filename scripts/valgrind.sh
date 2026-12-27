#!/bin/bash

valgrind -s --leak-check=full ./build/bin/fxtran -no-include -no-cpp $*
