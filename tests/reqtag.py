# SPDX-License-Identifier: BSD-3-Clause
"""Requirement tags for tests.

A test that shows a requirement says so: Python tests use the decorator, C tests a comment line `REQ: <id>[, <id>...]`.
An id is `<document> <clause>` with clause numbers only, e.g. "J3068/1 5.2" (documents: J3068, J3068/1, J3068/2, LIN 2.2A).
tools/req_coverage.py lists, for every requirement in oracle/requirements.py, the tests that show it, and the tags that name an
unknown requirement. Characterization tests of ported behaviour carry no REQ tag (they are not evidence about the standard).
"""


def req(*ids):
    def deco(fn):
        fn.__reqs__ = tuple(ids)
        return fn
    return deco
