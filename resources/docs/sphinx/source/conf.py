# Configuration file for the Sphinx documentation builder.
#
# For the full list of built-in configuration values, see the documentation:
# https://www.sphinx-doc.org/en/master/usage/configuration.html

# -- Project information -----------------------------------------------------
# https://www.sphinx-doc.org/en/master/usage/configuration.html#project-information

project = 'Sub-GHz Audio Transfer'
copyright = '2026, Silicon Labs'
author = 'Silicon Labs'

# -- General configuration ---------------------------------------------------
# https://www.sphinx-doc.org/en/master/usage/configuration.html#general-configuration

extensions = [
    "breathe",
    "exhale",
]

breathe_projects = {
    "Sub-GHz Audio Transfer": "../../xml"
}

breathe_default_project = "Sub-GHz Audio Transfer"

exhale_args = {
    "containmentFolder": "./api",
    "rootFileName": "library_root.rst",
    "rootFileTitle": "API Reference",
    "doxygenStripFromPath": "../../../../projects",
    "createTreeView": True,
#    "unabridgedOrphanKinds": {"dir", "file", "page", "function"},
}

templates_path = ['_templates']
exclude_patterns = []
