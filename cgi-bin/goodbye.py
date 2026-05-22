#test to see if the request body can be grabbed

import fileinput
import sys

if __name__ == "__main__":
	print("content-type: text/plain");
	print("status:   201 FAKE CGI STATUS\n");
	print("request content:\n'");

	for line in fileinput.input():
		# print("here comes a line:");
		print(line);

	# for line in sys.stdin:
	# 	print(line);

	print("'\nThat was the request content!\n");