IMAGE := stm32-cicd-toolchain:local
DOCKER_RUN := docker run --rm -v "$(CURDIR):/workspace" $(IMAGE)

.PHONY: docker-build build test sim lint size clean

docker-build:
	docker build -t $(IMAGE) -f docker/Dockerfile .

build:
	$(DOCKER_RUN) bash -c "cmake -B build/arm -G Ninja -DCMAKE_TOOLCHAIN_FILE=cmake/arm-none-eabi.cmake && cmake --build build/arm"

test:
	$(DOCKER_RUN) bash scripts/run_unit_tests.sh

sim: build
	$(DOCKER_RUN) bash scripts/run_sim_tests.sh

lint:
	$(DOCKER_RUN) bash scripts/lint.sh

size: build
	$(DOCKER_RUN) python3 scripts/size_check.py --elf build/arm/firmware.elf --budget size_budget.json --output size_report.json

clean:
	rm -rf build coverage renode-results size_report.json
