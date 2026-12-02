# pyswisseph3 Makefile
# libswe must point to the SE3 sources (symlink now, git submodule later).

PYTHON := python3

.DEFAULT_GOAL := build

.PHONY: build test sdist wheel docs clean

# build the module in place (swisseph3.*.so next to setup.py)
build:
	$(PYTHON) setup.py build_ext --inplace

# run the tests; tests/__init__.py sets SE_EPHE_PATH to tests/ (sefstars.txt)
test: build
	$(PYTHON) -m unittest discover -s tests -t .

# source distribution and wheel in dist/ (needs: pip install build)
sdist:
	$(PYTHON) -m build --sdist --no-isolation

wheel:
	$(PYTHON) -m build --wheel --no-isolation

# documentation in build/docs (needs: pip install sphinx myst-parser)
docs: build
	$(PYTHON) -m sphinx -b html docs build/docs

clean:
	rm -rf build dist *.egg-info swisseph3*.so
