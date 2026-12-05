build: manual.html manual.pdf

view: manual.pdf
	mupdf $^

# Needs pug-cli with the jstransformer-markdown-it and jstransformer-stylus filters.
%.html: %.pug
	pug -P $^

# Printed with headless Chrome or Edge, which handle the full-bleed page
# background and cover. Page size and margins come from the @page rule.
CHROME ?= chromium
%.pdf: %.html
	"$(CHROME)" --headless --disable-gpu --no-pdf-header-footer \
		--print-to-pdf="$(abspath $@)" "file://$(abspath $^)"

clean:
	rm -rfv *.pdf *.html
