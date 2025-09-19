#include "jpeg_image.h"

#include <array>
#include <fstream>
#include <stdio.h>
#include <setjmp.h>

#include <jpeglib.h>

using namespace std;

namespace img_lib {

    // СЃС‚СЂСѓРєС‚СѓСЂР° РёР· РїСЂРёРјРµСЂР° LibJPEG
    struct my_error_mgr {
        struct jpeg_error_mgr pub;
        jmp_buf setjmp_buffer;
    };

    typedef struct my_error_mgr* my_error_ptr;

    // С„СѓРЅРєС†РёСЏ РёР· РїСЂРёРјРµСЂР° LibJPEG
    METHODDEF(void)
        my_error_exit(j_common_ptr cinfo) {
        my_error_ptr myerr = (my_error_ptr)cinfo->err;
        (*cinfo->err->output_message) (cinfo);
        longjmp(myerr->setjmp_buffer, 1);
    }

    // С‚РёРї JSAMPLE С„Р°РєС‚РёС‡РµСЃРєРё РїСЃРµРІРґРѕРЅРёРј РґР»СЏ unsigned char
    void SaveScanlineToImage(const JSAMPLE* row, int y, Image& out_image) {
        Color* line = out_image.GetLine(y);
        for (int x = 0; x < out_image.GetWidth(); ++x) {
            const JSAMPLE* pixel = row + x * 3;
            line[x] = Color{ byte{pixel[0]}, byte{pixel[1]}, byte{pixel[2]}, byte{255} };
        }
    }

    Image LoadJPEG(const Path& file) {
        jpeg_decompress_struct cinfo;
        my_error_mgr jerr;

        FILE* infile;
        JSAMPARRAY buffer;
        int row_stride;

        // РўСѓС‚ РЅРµ РёР·Р±РµР¶Р°С‚СЊ С„СѓРЅРєС†РёРё РѕС‚РєСЂС‹С‚РёСЏ С„Р°Р№Р»Р° РёР· СЏР·С‹РєР° C,
        // РїРѕСЌС‚РѕРјСѓ РїСЂРёС…РѕРґРёС‚СЃСЏ РёСЃРїРѕР»СЊР·РѕРІР°С‚СЊ РєРѕРЅРІРµСЂС‚Р°С†РёСЋ РїСѓС‚Рё Рє string.
        // РџРѕРґ Visual Studio СЌС‚Рѕ РјРѕР¶РµС‚ Р±С‹С‚СЊ РѕРїР°СЃРЅРѕ, Рё РЅСѓР¶РЅРѕ РїСЂРёРјРµРЅРёС‚СЊ
        // РЅРµСЃС‚Р°РЅРґР°СЂС‚РЅСѓСЋ С„СѓРЅРєС†РёСЋ _wfopen
#ifdef _MSC_VER
        if ((infile = _wfopen(file.wstring().c_str(), L"rb")) == NULL) {
#else
        if ((infile = fopen(file.string().c_str(), "rb")) == NULL) {
#endif
            return {};
        }

        /* РЁР°Рі 1: РІС‹РґРµР»СЏРµРј РїР°РјСЏС‚СЊ Рё РёРЅРёС†РёР°Р»РёР·РёСЂСѓРµРј РѕР±СЉРµРєС‚ РґРµРєРѕРґРёСЂРѕРІР°РЅРёСЏ JPEG */

        cinfo.err = jpeg_std_error(&jerr.pub);
        jerr.pub.error_exit = my_error_exit;

        if (setjmp(jerr.setjmp_buffer)) {
            jpeg_destroy_decompress(&cinfo);
            fclose(infile);
            return {};
        }

        jpeg_create_decompress(&cinfo);

        /* РЁР°Рі 2: СѓСЃС‚Р°РЅР°РІР»РёРІР°РµРј РёСЃС‚РѕС‡РЅРёРє РґР°РЅРЅС‹С… */

        jpeg_stdio_src(&cinfo, infile);

        /* РЁР°Рі 3: С‡РёС‚Р°РµРј РїР°СЂР°РјРµС‚СЂС‹ РёР·РѕР±СЂР°Р¶РµРЅРёСЏ С‡РµСЂРµР· jpeg_read_header() */

        (void)jpeg_read_header(&cinfo, TRUE);

        /* РЁР°Рі 4: СѓСЃС‚Р°РЅР°РІР»РёРІР°РµРј РїР°СЂР°РјРµС‚СЂС‹ РґРµРєРѕРґРёСЂРѕРІР°РЅРёСЏ */

        // СѓСЃС‚Р°РЅРѕРІРёРј Р¶РµР»Р°РµРјС‹Р№ С„РѕСЂРјР°С‚ РёР·РѕР±СЂР°Р¶РµРЅРёСЏ
        cinfo.out_color_space = JCS_RGB;
        cinfo.output_components = 3;

        /* РЁР°Рі 5: РЅР°С‡РёРЅР°РµРј РґРµРєРѕРґРёСЂРѕРІР°РЅРёРµ */

        (void)jpeg_start_decompress(&cinfo);

        row_stride = cinfo.output_width * cinfo.output_components;

        buffer = (*cinfo.mem->alloc_sarray)
            ((j_common_ptr)&cinfo, JPOOL_IMAGE, row_stride, 1);

        /* РЁР°Рі 5a: РІС‹РґРµР»РёРј РёР·РѕР±СЂР°Р¶РµРЅРёРµ ImgLib */
        Image result(cinfo.output_width, cinfo.output_height, Color::Black());

        /* РЁР°Рі 6: while (РѕСЃС‚Р°СЋС‚СЃСЏ СЃС‚СЂРѕРєРё РёР·РѕР±СЂР°Р¶РµРЅРёСЏ) */
        /*                     jpeg_read_scanlines(...); */

        while (cinfo.output_scanline < cinfo.output_height) {
            int y = cinfo.output_scanline;
            (void)jpeg_read_scanlines(&cinfo, buffer, 1);

            SaveScanlineToImage(buffer[0], y, result);
        }

        /* РЁР°Рі 7: РћСЃС‚Р°РЅР°РІР»РёРІР°РµРј РґРµРєРѕРґРёСЂРѕРІР°РЅРёРµ */

        (void)jpeg_finish_decompress(&cinfo);

        /* РЁР°Рі 8: РћСЃРІРѕР±РѕР¶РґР°РµРј РѕР±СЉРµРєС‚ РґРµРєРѕРґРёСЂРѕРІР°РЅРёСЏ */

        jpeg_destroy_decompress(&cinfo);
        fclose(infile);

        return result;
    }

    bool SaveJPEG(const Path & file, const Image & image)
    {
        /* This struct contains the JPEG compression parameters and pointers to
       * working space (which is allocated as needed by the JPEG library).
       * It is possible to have several such structures, representing multiple
       * compression/decompression processes, in existence at once.  We refer
       * to any one struct (and its associated working data) as a "JPEG object".
       */
        jpeg_compress_struct cinfo;
        /* This struct represents a JPEG error handler.  It is declared separately
         * because applications often want to supply a specialized error handler
         * (see the second half of this file for an example).  But here we just
         * take the easy way out and use the standard error handler, which will
         * print a message on stderr and call exit() if compression fails.
         * Note that this struct must live as long as the main JPEG parameter
         * struct, to avoid dangling-pointer problems.
         */
        jpeg_error_mgr jerr;
        /* More stuff */
        FILE* outfile;		/* target file */
        JSAMPROW row_pointer[1];	/* pointer to JSAMPLE row[s] */
        int row_stride;		/* physical row width in image buffer */

        /* Step 1: allocate and initialize JPEG compression object */

        /* We have to set up the error handler first, in case the initialization
         * step fails.  (Unlikely, but it could happen if you are out of memory.)
         * This routine fills in the contents of struct jerr, and returns jerr's
         * address which we place into the link field in cinfo.
         */
        cinfo.err = jpeg_std_error(&jerr);
        /* Now we can initialize the JPEG compression object. */
        jpeg_create_compress(&cinfo);

        /* Step 2: specify data destination (eg, a file) */
        /* Note: steps 2 and 3 can be done in either order. */

        /* Here we use the library-supplied code to send compressed data to a
         * stdio stream.  You can also write your own code to do something else.
         * VERY IMPORTANT: use "b" option to fopen() if you are on a machine that
         * requires it in order to write binary files.
         */
        if ((outfile = fopen(file.string().c_str(), "wb")) == NULL) {
            return false;
        }
        jpeg_stdio_dest(&cinfo, outfile);

        /* Step 3: set parameters for compression */

        /* First we supply a description of the input image.
         * Four fields of the cinfo struct must be filled in:
         */
        cinfo.image_width = image.GetWidth(); 	/* image width and height, in pixels */
        cinfo.image_height = image.GetHeight();
        cinfo.input_components = 3;		/* # of color components per pixel */
        cinfo.in_color_space = JCS_RGB; 	/* colorspace of input image */
        /* Now use the library's routine to set default compression parameters.
         * (You must set at least cinfo.in_color_space before calling this,
         * since the defaults depend on the source color space.)
         */
        jpeg_set_defaults(&cinfo);
        /* Now you can set any non-default parameters you wish to.
         * Here we just illustrate the use of quality (quantization table) scaling:
         */

         /* Step 4: Start compressor */

         /* TRUE ensures that we will write a complete interchange-JPEG file.
          * Pass TRUE unless you are very sure of what you're doing.
          */
        jpeg_start_compress(&cinfo, TRUE);



        /* Step 5: while (scan lines remain to be written) */
        /*           jpeg_write_scanlines(...); */

        /* Here we use the library's state variable cinfo.next_scanline as the
         * loop counter, so that we don't have to keep track ourselves.
         * To keep things simple, we pass one scanline per call; you can pass
         * more if you wish, though.
         */
        row_stride = image.GetWidth() * 3;	/* JSAMPLEs per row in image_buffer */

        std::vector<JSAMPLE> image_buffer(row_stride);

        while (cinfo.next_scanline < cinfo.image_height) {

            int counter = 0;
            const img_lib::Color* line = image.GetLine(cinfo.next_scanline);
            for (int x = 0; x < cinfo.image_width; ++x)
            {
                image_buffer[counter] = static_cast<JSAMPLE>(line[x].r);
                image_buffer[counter + 1] = static_cast<JSAMPLE>(line[x].g);
                image_buffer[counter + 2] = static_cast<JSAMPLE>(line[x].b);
                counter += 3;
            }

            row_pointer[0] = image_buffer.data();
            (void)jpeg_write_scanlines(&cinfo, row_pointer, 1);
        }

        /* Step 6: Finish compression */

        jpeg_finish_compress(&cinfo);
        /* After finish_compress, we can close the output file. */
        fclose(outfile);

        /* Step 7: release JPEG compression object */

        /* This is an important step since it will release a good deal of memory. */
        jpeg_destroy_compress(&cinfo);

        /* And we're done! */
        return true;
    }
}// of namespace img_lib