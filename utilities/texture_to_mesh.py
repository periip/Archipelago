import argparse
import PIL.Image as Image
import numpy as np
from scipy.spatial import Delaunay, ConvexHull


def generate_mesh_from_texture(
    image_path,
    frame_width,
    frame_height,
    channel_index,
    frame_index,
    bounding_box,
    is_convex,
    output_file,
):
    image = Image.open("../assets/textures/" + image_path)
    image_array = np.array(image)
    frame = image_array[
        channel_index * frame_height : (channel_index + 1) * frame_height,
        frame_index * frame_width : (frame_index + 1) * frame_width,
    ]
    new_frame = np.zeros(frame.shape)
    new_frame[
        bounding_box[1] : bounding_box[1] + bounding_box[3],
        bounding_box[0] : bounding_box[0] + bounding_box[2],
    ] = frame[
        bounding_box[1] : bounding_box[1] + bounding_box[3],
        bounding_box[0] : bounding_box[0] + bounding_box[2],
    ]
    frame = new_frame
    frame = frame[:, :, 3] >= 0.5 * 255

    # Show in matplotlib
    import matplotlib.pyplot as plt

    plt.imshow(frame)
    plt.show()

    old_frame = frame.copy()

    verdict = input("Is this the correct frame? (y/n): ")
    if verdict[0].lower() == "y":
        pixel_coordinates = np.argwhere(frame) + 0.5
        # Construct 4 corner points for each value in frame
        points = []
        for x in range(frame.shape[0]):
            for y in range(frame.shape[1]):
                if frame[x, y]:
                    for dx, dy in [(0, 0), (1, 0), (0, 1), (1, 1)]:
                        points.append((x + dx, y + dy))
        points = np.array(points)
        # Transform all point to a 2D grid
        frame = np.zeros((frame.shape[0] + 1, frame.shape[1] + 1), dtype=bool)
        for point in points:
            frame[point[0], point[1]] = True

        # Only keep points with non-zero gradient on both directions
        # gradients = np.gradient(frame.astype(float), axis=0)
        outline = np.zeros(frame.shape, dtype=bool)
        for x in range(frame.shape[0]):
            for y in range(frame.shape[1]):
                if frame[x, y]:
                    # Check if there are 0 values in the 3x3 neighborhood
                    for dx in range(-1, 2):
                        for dy in range(-1, 2):
                            outline[x, y] = (
                                outline[x, y]
                                or (
                                    0 <= x + dx < frame.shape[0]
                                    and 0 <= y + dy < frame.shape[1]
                                    and not frame[x + dx, y + dy]
                                )
                                or not (
                                    0 <= x + dx < frame.shape[0]
                                    and 0 <= y + dy < frame.shape[1]
                                )
                            )

        interest_points = []
        for x in range(frame.shape[0]):
            for y in range(frame.shape[1]):
                check = True
                if outline[x, y]:
                    # Check if there are 0 values in the 3x3 neighborhood
                    if (
                        x > 0
                        and x < frame.shape[0] - 1
                        and outline[x - 1, y]
                        and outline[x + 1, y]
                    ):
                        check = False
                    elif (
                        y > 0
                        and y < frame.shape[1] - 1
                        and outline[x, y - 1]
                        and outline[x, y + 1]
                    ):
                        check = False
                    if check:
                        interest_points.append((x, y))

        interest_points = np.array(interest_points)
        if is_convex:
            interest_points = interest_points[ConvexHull(interest_points).vertices]
        # interest_points = np.argwhere(outline)
        tri = Delaunay(interest_points)
        # Check if each tri lies inside the frame pixels
        valid_triangles = set()
        for pixel in pixel_coordinates:
            # For each triangle, check if it contains the point (x, y)
            for simplex in tri.simplices:
                p1 = interest_points[simplex[0]]
                p2 = interest_points[simplex[1]]
                p3 = interest_points[simplex[2]]

                s1 = np.cross(p2 - p1, pixel - p1)
                s2 = np.cross(p3 - p2, pixel - p2)
                s3 = np.cross(p1 - p3, pixel - p3)

                if (s1 >= 0 and s2 >= 0 and s3 >= 0) or (
                    s1 <= 0 and s2 <= 0 and s3 <= 0
                ):
                    valid_triangles.add(tuple(simplex))
        # vertices = interest_points[tri.simplices]
        # plt.triplot(interest_points[:, 0], interest_points[:, 1], tri.simplices)
        valid_triangles = np.array(list(valid_triangles))
        interest_points[:, 0] = (frame.shape[0] - 1) - interest_points[:, 0]

        fig, ax = plt.subplots(1, 2)
        ax[0].set_ylim(0, frame.shape[0])
        ax[0].set_xlim(0, frame.shape[1])
        ax[0].set_aspect("equal")
        ax[0].triplot(interest_points[:, 1], interest_points[:, 0], valid_triangles)
        ax[0].plot(interest_points[:, 1], interest_points[:, 0], "o")

        ax[1].imshow(old_frame)
        plt.show()

        # Normalize to [-0.5, 0.5]
        interest_points = interest_points.astype(np.float64)
        interest_points = (
            interest_points / np.array([[frame.shape[0] - 1, frame.shape[1] - 1]]) - 0.5
        )

        # Output as obj file
        with open(output_file, "w") as f:
            for point in interest_points:
                f.write(f"v {point[1]} 0 {point[0]}\n")
            for triangle in valid_triangles:
                f.write(f"f {triangle[0] + 1} {triangle[1] + 1} {triangle[2] + 1}\n")


def main():
    parser = argparse.ArgumentParser(
        description="Extract frames from a strip and stitch them together"
    )
    parser.add_argument("image", help="Input animation strip image")

    parser.add_argument(
        "--size",
        nargs=2,
        type=int,
        required=True,
        metavar=("W", "H"),
        help="Frame size",
    )

    parser.add_argument("--channel", type=int, required=True, help="Channel index")

    parser.add_argument("--frame", type=int, required=True, help="Frame index")

    parser.add_argument(
        "--transposed", type=bool, default=False, help="Whether the strip is transposed"
    )

    parser.add_argument(
        "--use-ratio",
        type=bool,
        default=False,
        help="Whether to use default ratio cutting for bounding box",
    )

    parser.add_argument(
        "--ratio",
        type=float,
        default=0.3,
        help="The ratio to cut from the frame for bounding box (used when --use-ratio is True)",
    )

    parser.add_argument(
        "--bounding_box",
        nargs=4,
        default=[-1, -1, -1, -1],
        type=int,
        metavar=("X", "Y", "W", "H"),
        help="Bounding box of the frame in the strip",
    )

    parser.add_argument(
        "--convex",
        type=bool,
        default=False,
        help="Whether the collider must be convex",
    )

    parser.add_argument(
        "--output", default="output.obj", help="Output mesh file (obj format)"
    )

    args = parser.parse_args()
    generate_mesh_from_texture(
        args.image,
        args.size[0],
        args.size[1],
        args.frame if args.transposed else args.channel,
        args.channel if args.transposed else args.frame,
        (
            [
                0,
                args.size[1] - int(args.size[1] * args.ratio),
                args.size[0],
                int(args.size[1] * args.ratio),
            ]
            if args.use_ratio
            else (
                [0, 0, args.size[0], args.size[1]]
                if args.bounding_box[0] == -1
                else args.bounding_box
            )
        ),
        args.convex,
        args.output,
    )


main()
