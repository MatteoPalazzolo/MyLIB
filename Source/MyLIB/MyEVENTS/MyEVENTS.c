#include "MyEVENTS.h"

void_callback_t callback_buffer[64] = { 0 };

void MyEVENTS_add_callback(void_callback_t callback) {
	// queue.add(callback)
}

void MyEVENTS_run_events() {
	// foreach callback in queue : callback()
}



// -event1- event2 event3 0 0 0
//			^

// event4 event2 event3 0 0 0
//		  ^

// event2 event3 0 0 0
//		  ^
