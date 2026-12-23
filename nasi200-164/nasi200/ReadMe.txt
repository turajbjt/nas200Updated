============ NAS200 source codes ==========================================
NAS200_V34R62_GPL.tgz

   Folder           						Description                   
   -----------------------  				------------------------------------------------
   /NAS200_V34R62_GPL/ecos					Boot loader and its compiler
   /NAS200_V34R62_GPL/gcc-3.3.4-glibc-2.3.2	ToolChains
   /NAS200_V34R62_GPL/source   				Application 
    
    
   /NAS200_V34R62_GPL/linux-2.6.19/      	Linux_Kernel
   
   /NAS200_V34R62_GPL/Makefile       		A make file to build "Linux_Kernel" and "File_System" 
    
   /NAS200_V34R62_GPL/images/         		Binaries of "Loader", "Linux_Kernel" and "File_System" are put here.
		     	  							Also include a tool to combine "Loader", "Linux_Kernel" and "File_System".

============ NAS200 FW binary (NAS200_V34R62.bin) build procedure ===========
1. Install NAS200 source codes and change to the source code folder
   Un-tar "NAS200_V34R62_GPL.tgz" to a source code folder.
   change to the source code folder.
   	
2. Build F/W binrary
	#make all
	images/NAS200_V34R62.bin is the F/W binary.

3. Build the Boot Loader
	#make loader
	images/redboot.bin is the new boot loader.
