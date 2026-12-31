# Scripal: prerequisites for common usage

## Text tools 
To search docx or PDF files with Scripal, you need external utilities:

### pandoc

install from [https://pandoc.org/installing.html](https://pandoc.org/installing.html)

On **Linux** systems, the package is usually in the standard repository. 

**Ubuntu**: [https://launchpad.net/ubuntu/plucky/+package/pandoc](https://launchpad.net/ubuntu/plucky/+package/pandoc)

**Debian**: [https://packages.debian.org/bookworm/pandoc](https://packages.debian.org/bookworm/pandoc)

**Fedora**: [https://packages.fedoraproject.org/pkgs/pandoc/pandoc/](https://packages.fedoraproject.org/pkgs/pandoc/pandoc/)

**Windows**: [https://github.com/jgm/pandoc/releases/tag/3.5](https://github.com/jgm/pandoc/releases/tag/3.5)

Under **Windows**, specify the path to the pandoc binary in **config.frmReader** or put the binary in the same folder as scripal. 

### pdftotext (poppler-utils)

install from [https://www.xpdfreader.com/pdftotext-man.html](https://www.xpdfreader.com/pdftotext-man.html)

On **Linux** systems, the package is usually in the standard repository. 

**Ubuntu**: [https://launchpad.net/ubuntu/plucky/+package/poppler-utils](https://launchpad.net/ubuntu/plucky/+package/poppler-utils)

**Debian**: [https://packages.debian.org/bookworm/poppler-utils](https://packages.debian.org/bookworm/poppler-utils)

**Fedora**: [https://packages.fedoraproject.org/pkgs/poppler/poppler-utils/](https://packages.fedoraproject.org/pkgs/poppler/poppler-utils/)

**Windows**: [http://www.xpdfreader.com/download.html](http://www.xpdfreader.com/download.html)

Under **Windows**, specify the path to the pdftotext binary in **config.pdfReader** or put the binary in the same folder as scripal. 

 