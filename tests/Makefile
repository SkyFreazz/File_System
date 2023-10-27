.PHONY: test clean

test: 
	@cd $(DIR)
	echo $$(pwd)
	@killall server 2> /dev/null; \
	killall client 2> /dev/null; \
	rm -rf $(DIR)/tests/results
	@rm -rf $(DIR)/tests/to_check
	@mkdir $(DIR)/tests/results
	@mkdir $(DIR)/tests/to_check
	@mkdir -p $(DIR)/tests/server
	@mkdir -p $(DIR)/tests/client
	@mkdir -p $(DIR)/tests/to_check
	@rm -f $(DIR)/tests/Tests.log
	@rm -f $(DIR)/tests/Debug.txt
	@touch $(DIR)/tests/Tests.log
	@touch $(DIR)/tests/Debug.txt
	@echo "In an [X,Y] answer of a test, where X and Y are 'OK' or 'FAIL',"
	@echo "  - X checks the expected printings of the client on its standard output"
	@echo "  - Y checks the expected content of directories at the end of the test"
	@echo "Test logs (i.e. detailed outputs) are recorded in tests/Tests.log"
	@echo ""
	@echo "Test both sides together"
	@for t in $$(ls $(DIR)/tests/test*); do \
		echo "===================================================" >> $(DIR)/tests/Tests.log; \
		echo "=================================== Test: $$(basename $$t)" >> $(DIR)/tests/Tests.log; \
		rm -rf $(DIR)/tests/server/$$(basename $$t)/; \
		mkdir -p $(DIR)/tests/server/$$(basename $$t)/; \
		rm -rf $(DIR)/tests/client/$$(basename $$t)/; \
		mkdir -p $(DIR)/tests/client/$$(basename $$t)/; \
		cp $(DIR)/reset/EDclient/* $(DIR)/tests/client/$$(basename $$t)/; \
		cp $(DIR)/reset/EDserver/* $(DIR)/tests/server/$$(basename $$t)/; \
		cd $(DIR)/bin/EDserver&& \
		(./server -directory $(DIR)/tests/server/$$(basename $$t)/ -p -quotasize 200000 -quotanumber 8 >> $(DIR)/tests/Tests.log 2>&1 & sleep 0.01) >> $(DIR)/tests/Debug.txt 2>&1; \
		cd $(DIR)/bin/EDclient&& \
		(./client 127.0.0.1 49152 -p -directory $(DIR)/tests/client/$$(basename $$t)/ -analyze $(DIR)/tests/$$(basename $$t) > $(DIR)/tests/results/$$(basename $$t) 2>>$(DIR)/tests/Tests.log) >> $(DIR)/tests/Debug.txt 2>&1; \
		ls $(DIR)/tests/client/$$(basename $$t) > $(DIR)/tests/results/$$(basename $$t)_dirs; \
		ls $(DIR)/tests/server/$$(basename $$t) >> $(DIR)/tests/results/$$(basename $$t)_dirs; \
		if diff -q $(DIR)/tests/golden/$$(basename $$t) $(DIR)/tests/results/$$(basename $$t) > /dev/null; then \
			if diff -q $(DIR)/tests/golden/$$(basename $$t)_dirs $(DIR)/tests/results/$$(basename $$t)_dirs > /dev/null; then \
				echo "[OK,OK] $$(basename $$t .in)"; \
			else \
				echo "[OK,FAILED] $$(basename $$t .in)"; \
			fi; \
		else \
			if diff -q $(DIR)/tests/golden/$$(basename $$t)_dirs $(DIR)/tests/results/$$(basename $$t)_dirs > /dev/null; then \
				echo "[FAILED,OK] $$(basename $$t .in)"; \
			else \
				echo "[FAILED,FAILED] $$(basename $$t .in)"; \
			fi; \
		fi; \
		killall server 2> /dev/null; \
		killall client 2> /dev/null; \
		cd $(DIR); \
	done
	@echo ""
	@echo "Test client side w.r.t provided server"
	@for t in $$(ls $(DIR)/tests/test*); do \
		echo "===================================================" >> $(DIR)/tests/Tests.log; \
		echo "=================================== Test: $$(basename $$t)" >> $(DIR)/tests/Tests.log; \
		rm -rf $(DIR)/tests/server/$$(basename $$t)/; \
		mkdir -p $(DIR)/tests/server/$$(basename $$t)/; \
		rm -rf $(DIR)/tests/client/$$(basename $$t)/; \
		mkdir -p $(DIR)/tests/client/$$(basename $$t)/; \
		cp $(DIR)/reset/EDclient/* $(DIR)/tests/client/$$(basename $$t)/; \
		cp $(DIR)/reset/EDserver/* $(DIR)/tests/server/$$(basename $$t)/; \
		cd $(DIR)/tools&& \
		(./server -directory $(DIR)/tests/server/$$(basename $$t)/ -p -quotasize 200000 -quotanumber 8 >> $(DIR)/tests/Tests.log 2>&1 & sleep 0.01) >> $(DIR)/tests/Debug.txt 2>&1; \
		cd $(DIR)/bin/EDclient&& \
		(./client 127.0.0.1 49152 -p -directory $(DIR)/tests/client/$$(basename $$t)/ -analyze $(DIR)/tests/$$(basename $$t) > $(DIR)/tests/results/$$(basename $$t) 2>>$(DIR)/tests/Tests.log) >> $(DIR)/tests/Debug.txt 2>&1; \
		ls $(DIR)/tests/client/$$(basename $$t) > $(DIR)/tests/results/$$(basename $$t)_dirs; \
		ls $(DIR)/tests/server/$$(basename $$t) >> $(DIR)/tests/results/$$(basename $$t)_dirs; \
		if diff -q $(DIR)/tests/golden/$$(basename $$t) $(DIR)/tests/results/$$(basename $$t) > /dev/null; then \
			if diff -q $(DIR)/tests/golden/$$(basename $$t)_dirs $(DIR)/tests/results/$$(basename $$t)_dirs > /dev/null; then \
				echo "[OK,OK] $$(basename $$t .in)"; \
			else \
				echo "[OK,FAILED] $$(basename $$t .in)"; \
			fi; \
		else \
			if diff -q $(DIR)/tests/golden/$$(basename $$t)_dirs $(DIR)/tests/results/$$(basename $$t)_dirs > /dev/null; then \
				echo "[FAILED,OK] $$(basename $$t .in)"; \
			else \
				echo "[FAILED,FAILED] $$(basename $$t .in)"; \
			fi; \
		fi; \
		killall server 2> /dev/null; \
		killall client 2> /dev/null; \
		cd $(DIR); \
	done
	@echo ""
	@echo "Test server side w.r.t provided client"
	@for t in $$(ls $(DIR)/tests/test*); do \
		echo "===================================================" >> $(DIR)/tests/Tests.log; \
		echo "=================================== Test: $$(basename $$t)" >> $(DIR)/tests/Tests.log; \
		rm -rf $(DIR)/tests/server/$$(basename $$t)/; \
		mkdir -p $(DIR)/tests/server/$$(basename $$t)/; \
		rm -rf $(DIR)/tests/client/$$(basename $$t)/; \
		mkdir -p $(DIR)/tests/client/$$(basename $$t)/; \
		cp $(DIR)/reset/EDclient/* $(DIR)/tests/client/$$(basename $$t)/; \
		cp $(DIR)/reset/EDserver/* $(DIR)/tests/server/$$(basename $$t)/; \
		cd $(DIR)/bin/EDserver&& \
		(./server -directory $(DIR)/tests/server/$$(basename $$t)/ -p -quotasize 200000 -quotanumber 8 >> $(DIR)/tests/Tests.log 2>&1 & sleep 0.01) >> $(DIR)/tests/Debug.txt 2>&1; \
		cd $(DIR)/tools&& \
		(./client 127.0.0.1 49152 -p -directory $(DIR)/tests/client/$$(basename $$t)/ -analyze $(DIR)/tests/$$(basename $$t) > $(DIR)/tests/results/$$(basename $$t) 2>>$(DIR)/tests/Tests.log) >> $(DIR)/tests/Debug.txt 2>&1; \
		ls $(DIR)/tests/client/$$(basename $$t) > $(DIR)/tests/results/$$(basename $$t)_dirs; \
		ls $(DIR)/tests/server/$$(basename $$t) >> $(DIR)/tests/results/$$(basename $$t)_dirs; \
		if diff -q $(DIR)/tests/golden/$$(basename $$t) $(DIR)/tests/results/$$(basename $$t) > /dev/null; then \
			if diff -q $(DIR)/tests/golden/$$(basename $$t)_dirs $(DIR)/tests/results/$$(basename $$t)_dirs > /dev/null; then \
				echo "[OK,OK] $$(basename $$t .in)"; \
			else \
				echo "[OK,FAILED] $$(basename $$t .in)"; \
			fi; \
		else \
			if diff -q $(DIR)/tests/golden/$$(basename $$t)_dirs $(DIR)/tests/results/$$(basename $$t)_dirs > /dev/null; then \
				echo "[FAILED,OK] $$(basename $$t .in)"; \
			else \
				echo "[FAILED,FAILED] $$(basename $$t .in)"; \
			fi; \
		fi; \
		killall server 2> /dev/null; \
		killall client 2> /dev/null; \
		cd $(DIR); \
	done
	@echo ""
	@echo "Test client w.r.t buggy server"
	@echo "Tests with '_CHCK' suffix require human check as result is underspecified"
	@echo "They can be found in directory to_check"
	@for seed in 5 8 14 16 25 36 42; do \
		for t in $$(ls $(DIR)/tests/seedsrv$${seed}_*); do \
			echo "===================================================" >> $(DIR)/tests/Tests.log; \
			echo "=================================== Test: $$(basename $$t)" >> $(DIR)/tests/Tests.log; \
			rm -rf $(DIR)/tests/server/$$(basename $$t)/; \
			mkdir -p $(DIR)/tests/server/$$(basename $$t)/; \
			rm -rf $(DIR)/tests/client/$$(basename $$t)/; \
			mkdir -p $(DIR)/tests/client/$$(basename $$t)/; \
			cp $(DIR)/reset/EDclient/* $(DIR)/tests/client/$$(basename $$t)/; \
			cp $(DIR)/reset/EDserver/* $(DIR)/tests/server/$$(basename $$t)/; \
			cd $(DIR)/tools&& \
			(./server -directory $(DIR)/tests/server/$$(basename $$t)/ -p -seed $$seed>> $(DIR)/tests/Tests.log 2>&1 & sleep 0.01) >> $(DIR)/tests/Debug.txt 2>&1; \
			cd $(DIR)/bin/EDclient&& \
			(./client 127.0.0.1 49152 -p -directory $(DIR)/tests/client/$$(basename $$t)/ -analyze $(DIR)/tests/$$(basename $$t) > $(DIR)/tests/results/$$(basename $$t) 2>>$(DIR)/tests/Tests.log) >> $(DIR)/tests/Debug.txt 2>&1; \
			ls $(DIR)/tests/client/$$(basename $$t) > $(DIR)/tests/results/$$(basename $$t)_dirs; \
			ls $(DIR)/tests/server/$$(basename $$t) >> $(DIR)/tests/results/$$(basename $$t)_dirs; \
			if diff -q $(DIR)/tests/golden/$$(basename $$t) $(DIR)/tests/results/$$(basename $$t) > /dev/null; then \
				if diff -q $(DIR)/tests/golden/$$(basename $$t)_dirs $(DIR)/tests/results/$$(basename $$t)_dirs > /dev/null; then \
					echo "[OK,OK] $$(basename $$t .in)"; \
				else \
					echo "[OK,FAILED] $$(basename $$t .in)"; \
				fi; \
			else \
				if diff -q $(DIR)/tests/golden/$$(basename $$t)_dirs $(DIR)/tests/results/$$(basename $$t)_dirs > /dev/null; then \
					echo "[FAILED,OK] $$(basename $$t .in)"; \
				else \
					echo "[FAILED,FAILED] $$(basename $$t .in)"; \
				fi; \
			fi; \
			killall server 2> /dev/null; \
			killall client 2> /dev/null; \
			cd $(DIR); \
		done; \
	done
	@for t in $$(ls $(DIR)/tests/results/*_CHCK); do \
		ln -f $$t $(DIR)/tests/to_check/$$(basename $$t); \
		ln -f $(DIR)/tests/golden/$$(basename $$t) $(DIR)/tests/to_check/$$(basename $$t)_ref; \
	done

clean:
	rm -rf results server client to_check Debug.txt Tests.log


