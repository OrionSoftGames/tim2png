#include <stdio.h>
#include <stdlib.h>
#include "lodepng.h"

int				ncolors;
unsigned char	palette[256][3];
unsigned short	width, height, CLUT[256];
unsigned char	*image = NULL;

void	SavePNG(char *outname)
{
	unsigned char	*buffer;
	size_t			buffersize;
	LodePNG_Encoder	encoder;

	LodePNG_Encoder_init(&encoder);
	encoder.settings.zlibsettings.windowSize = 2048;
	LodePNG_encode(&encoder, &buffer, &buffersize, image, width, height);
	LodePNG_saveFile(buffer, buffersize, outname);
	LodePNG_Encoder_cleanup(&encoder);

	free(buffer);
	free(image);
}

void    RipTim(FILE *in)
{
	int				i;
	unsigned int	d, *igptr;
	unsigned short	color;
	unsigned char	pixel, pixel2;

	fread(&d, 1, 4, in);
	if (d == 0x10)      // tim header
	{
		fread(&d, 1, 4, in);
		if (d & 8)	// Palette
		{
			if (d & 1)			// 8bits
				ncolors = 256;
			else
				ncolors = 16;	// 4bits

			fseek(in, 12, SEEK_CUR);	// Skip CLUT Header
			for (i = 0; i < ncolors; i++)
			{
				fread(&color, 1, 2, in);
				CLUT[i] = color;
				palette[i][0] = ((color >> 7) & 0xF8) | ((color >> 12) & 7);
				palette[i][1] = ((color >> 2) & 0xF8) | ((color >>  7) & 7);
				palette[i][2] = ((color << 3) & 0xF8) | ((color >>  2) & 7);
			}

			fseek(in, 8, SEEK_CUR);	// Skip PIXELS Header
			fread(&width, 1, 2, in);
			fread(&height, 1, 2, in);

			width *= 2;
			if (ncolors == 16)
			{
				width *= 2;
				image = malloc(width * height * 4);
				igptr = (unsigned int *)image;

				for (i = 0; i < width * height; i++)
				{
					fread(&pixel2, 1, 1, in);
					pixel = pixel2 >> 4;
					pixel2 = pixel2 & 0xF;
					if (CLUT[pixel2] == 0)
						igptr[i] = 0;
					else
						igptr[i] = 0xFF000000 | (palette[pixel2][0] << 16) | (palette[pixel2][1] << 8) | palette[pixel2][2];
					i++;
					if (CLUT[pixel] == 0)
						igptr[i] = 0;
					else
						igptr[i] = 0xFF000000 | (palette[pixel][0] << 16) | (palette[pixel][1] << 8) | palette[pixel][2];
				}
			}
			else
			{
				image = malloc(width * height * 4);
				igptr = (unsigned int *)image;

				for (i = 0; i < width * height; i++)
				{
					fread(&pixel, 1, 1, in);
					if (CLUT[pixel] == 0)
						igptr[i] = 0;
					else
						igptr[i] = 0xFF000000 | (palette[pixel][0] << 16) | (palette[pixel][1] << 8) | palette[pixel][2];
				}
			}
		}
		else		// True Color
		{
			fseek(in, 8, SEEK_CUR);	// Skip PIXELS Header
			fread(&width, 1, 2, in);
			fread(&height, 1, 2, in);

			if (d == 2)	// 15bits
			{
				image = malloc(width * height * 4);
				igptr = (unsigned int *)image;

				for (i = 0; i < width * height; i++)
				{
					fread(&color, 1, 2, in);
					if (color == 0)
						igptr[i] = 0;
					else
						igptr[i] =	0xFF000000 |	// Alpha
									((((color >> 7) & 0xF8) | ((color >> 12) & 7)) << 16) |	// R
									((((color >> 2) & 0xF8) | ((color >>  7) & 7)) <<  8) |	// G
									(((color << 3) & 0xF8) | ((color >>  2) & 7));			// B
				}
			}
			else		// 24bits
			{
				unsigned char	rgb[3];

				width /= 3;
				width *= 2;
				image = malloc(width * height * 4);
				igptr = (unsigned int *)image;

				for (i = 0; i < width * height; i++)
				{
					fread(rgb, 1, 3, in);
					igptr[i] = 0xFF000000 | (rgb[2] << 16) | (rgb[1] << 8) | rgb[0];
				}
			}
		}
	}
	else
		printf("Wrong TIM file format !\n\n");
	fclose(in);
}


int main(int argc, char *argv[])
{
	FILE	*in;

	if (argc > 2)
	{
		in = fopen(argv[1], "rb");
		if (!in)
		{
			printf("Cannot open file %s\n\n", argv[1]);
			return (-1);
		}
		RipTim(in);
		SavePNG(argv[2]);
	}
	else
		printf("TIM2PNG by Orion_ [2016]\n\nConvert PS1 TIM image to PNG with Alpha\n\nUsage: tim2png file.tim file.png\n\n");

	return 0;
}
