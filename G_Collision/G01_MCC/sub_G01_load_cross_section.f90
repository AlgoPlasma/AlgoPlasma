!> @file sub_G01_load_cross_section.f90
!> @brief Load tabulated collision cross-section data.
!>
!> @details
!> Reads a two-column table from ``path`` into ``cross_section``. The first
!> column is energy in eV and the second column is the cross section,
!> normally in square meters. Supply at least two finite, nonnegative rows with strictly increasing energy
!> nodes. If fewer than ``Nmax`` lines are present, the remaining energy
!> entries are extrapolated and the last cross-section value is held constant.
!>
!> @author Lihuan XIE (2025/12/18)
!> @author Updates: Baisheng Wang (Codex-assisted)
!>
!> @param[in] Nmax Maximum number of table rows to load.
!> @param[out] cross_section Table ``(1:2,1:Nmax)``. Row 1 stores energies and
!>   row 2 stores the corresponding cross sections.
!> @param[in] path Path to the cross-section data file.

subroutine sub_G01_load_cross_section(Nmax,cross_section,path)

    use, intrinsic :: ieee_arithmetic, only: ieee_is_finite
    use, intrinsic :: iso_fortran_env, only: error_unit,iostat_end,iostat_eor
    implicit none
    integer,intent(in) :: Nmax
    real,intent(out) :: cross_section(2,Nmax)
    character(len=*),intent(in) :: path
    character(4096) :: line
    character(256) :: message
    character :: extra
    integer :: unit,stat,n,line_no,k,chars
    real :: de,row(2)

    if (Nmax < 2) error stop "G01 requires Nmax >= 2"
    open(newunit=unit,file=path,status="old",action="read",iostat=stat,iomsg=message)
    if (stat /= 0) then
        write(error_unit,*) "G01 cannot open ",trim(path)," ",trim(message)
        error stop 1
    end if
    n = 0
    line_no = 0
    do
        ! Read one complete record. A missing column must not consume the next row.
        read(unit,'(a)',advance='no',size=chars,iostat=stat) line
        if (stat == iostat_end) exit
        line_no = line_no+1
        if (stat /= iostat_eor) error stop "G01 unreadable or oversized cross-section record"
        k = scan(line,'!#')
        if (k > 0) line(k:)=' '
        do k=1,chars
            if (line(k:k) == achar(9)) line(k:k)=' '
        end do
        line=adjustl(line)
        if (len_trim(line)==0) cycle
        if (n >= Nmax) then
            write(error_unit,'(a)') "ERROR: i > Nmax in sub_G01_load_cross_section."
            stop 1
        end if
        ! Disallow list-directed repetition, slash termination and missing fields.
        if (scan(line,'*/')>0 .or. line(len_trim(line):len_trim(line))==',') &
            error stop "G01 invalid cross-section record"
        row=-1.0
        read(line,*,iostat=stat) row,extra
        ! Exactly two numbers exhaust the internal record when reading extra.
        if (stat /= iostat_end .or. .not.all(ieee_is_finite(row))) then
            write(error_unit,*) trim(path)," line ",line_no
            error stop "G01 invalid cross-section record"
        end if
        if (any(row < 0.0)) error stop "G01 negative or missing energy or cross section"
        if (n > 0) then
            if (row(1) <= cross_section(1,n)) error stop "G01 energies must increase strictly"
        end if
        n=n+1
        cross_section(:,n)=row
    end do
    close(unit)
    if (n < 2) error stop "G01 requires at least two data rows"
    de=cross_section(1,n)-cross_section(1,n-1)
    do k=n+1,Nmax
        if (de>huge(de)-cross_section(1,k-1)) error stop "G01 padding energy overflow"
        cross_section(1,k)=cross_section(1,k-1)+de
        if (cross_section(1,k)<=cross_section(1,k-1)) error stop "G01 padding energy not representable"
        cross_section(2,k)=cross_section(2,n)
    end do
end subroutine sub_G01_load_cross_section

! 2026-12-16 19:15 +08:00 | Baisheng Wang (Codex-assisted)

! 2026-12-16 20:30 +08:00 | Baisheng Wang (Codex-assisted)

! 2026-12-17 11:05 +08:00 | Baisheng Wang (Codex-assisted)
