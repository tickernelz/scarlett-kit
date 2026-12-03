static bool sk_pc_format_is_depth(uint32_t format)
{
    switch (format)
    {
    case 19:
    case 20:
    case 39:
    case 40:
    case 44:
    case 45:
    case 53:
    case 55:
    case 118:
        return true;
    default:
        return false;
    }
}
