#test to see if the request body can be grabbed

import fileinput
import sys

if __name__ == "__main__":
	print("content-type: text/plain\r\n");
	print("status:   201 FAKE CGI STATUS\r\n\r\nrequest content:'");

	for line in fileinput.input():
		# print("here comes a line:");
		print(line);

	# for line in sys.stdin:
	# 	print(line);

	print("'\nThat was the request content!\r\n\r\n");